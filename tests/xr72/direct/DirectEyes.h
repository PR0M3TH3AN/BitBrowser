// SPDX-License-Identifier: MIT
#pragma once
#include "DirectPair.h"

#if BITBROWSER_DIRECT_EYES
#include <android/hardware_buffer.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <fcntl.h>
#endif

namespace bitbrowser {

#if BITBROWSER_DIRECT_EYES
// Render thread only. Each frame owns one imported texture for both eyes.
// Stay on the existing opaque stereo path, using the same external sampler.
class DirectEyes {
  using Phase = DirectPair::Phase;
  AHardwareBuffer* buffer_ = nullptr;
  EGLDisplay display_ = EGL_NO_DISPLAY;
  EGLContext context_ = EGL_NO_CONTEXT;
  GLuint texture_ = 0;
  unsigned eyes_ = 0;

  template <class T>
  static T Lookup(const char* name) { return reinterpret_cast<T>(eglGetProcAddress(name)); }
  const PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC client_ =
      Lookup<PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC>("eglGetNativeClientBufferANDROID");
  const PFNEGLCREATEIMAGEKHRPROC image_ = Lookup<PFNEGLCREATEIMAGEKHRPROC>("eglCreateImageKHR");
  const PFNEGLDESTROYIMAGEKHRPROC destroy_ = Lookup<PFNEGLDESTROYIMAGEKHRPROC>("eglDestroyImageKHR");
  const PFNGLEGLIMAGETARGETTEXTURE2DOESPROC attach_ =
      Lookup<PFNGLEGLIMAGETARGETTEXTURE2DOESPROC>("glEGLImageTargetTexture2DOES");
  const PFNEGLCREATESYNCKHRPROC sync_ = Lookup<PFNEGLCREATESYNCKHRPROC>("eglCreateSyncKHR");
  const PFNEGLDESTROYSYNCKHRPROC free_ = Lookup<PFNEGLDESTROYSYNCKHRPROC>("eglDestroySyncKHR");
  const PFNEGLWAITSYNCKHRPROC wait_ = Lookup<PFNEGLWAITSYNCKHRPROC>("eglWaitSyncKHR");
  const PFNEGLDUPNATIVEFENCEFDANDROIDPROC export_ =
      Lookup<PFNEGLDUPNATIVEFENCEFDANDROIDPROC>("eglDupNativeFenceFDANDROID");

  void Clear() {
    if (texture_ && context_ == eglGetCurrentContext())
      glDeleteTextures(1, &texture_);
    if (buffer_) AHardwareBuffer_release(buffer_);
    buffer_ = nullptr;
    texture_ = 0;
    eyes_ = 0;
  }

  bool Import(int width, int height) {
    AHardwareBuffer_Desc info{};
    AHardwareBuffer_describe(buffer_, &info);
    if (info.width != unsigned(width) || info.height != unsigned(height) ||
        info.layers != 1 || info.format != AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM ||
        !(info.usage & AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE) ||
        (info.usage & AHARDWAREBUFFER_USAGE_PROTECTED_CONTENT))
      return false;
    EGLClientBuffer client = client_(buffer_);
    if (!client) return false;
    const EGLint preserve[] = {EGL_IMAGE_PRESERVED_KHR, EGL_TRUE, EGL_NONE};
    EGLImageKHR image = image_(display_, EGL_NO_CONTEXT, EGL_NATIVE_BUFFER_ANDROID, client, preserve);
    if (image == EGL_NO_IMAGE_KHR) return false;
    GLint previous = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_EXTERNAL_OES, &previous);
    glGenTextures(1, &texture_);
    if (texture_) {
      glBindTexture(GL_TEXTURE_EXTERNAL_OES, texture_);
      glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      attach_(GL_TEXTURE_EXTERNAL_OES, image);
      glBindTexture(GL_TEXTURE_EXTERNAL_OES, previous);
    }
    destroy_(display_, image);
    return texture_ && glGetError() == GL_NO_ERROR;
  }

 public:
  ~DirectEyes() { Clear(); }
  GLuint Texture() const { return texture_; }
  void Drawn(bool right) { if (texture_) eyes_ |= right ? 2u : 1u; }
  bool Both() const { return eyes_ == 3; }

  template <class Shared>
  bool Start(Shared* shared, uint64_t number, uint32_t generation, int width, int height) {
    if (buffer_ || width <= 0 || height <= 0 || (width & 1) || !client_ || !image_ ||
        !destroy_ || !attach_ || !sync_ || !free_ || !wait_ || !export_)
      return false;
    display_ = eglGetCurrentDisplay();
    context_ = eglGetCurrentContext();
    if (display_ == EGL_NO_DISPLAY || context_ == EGL_NO_CONTEXT) return false;
    int fd = -1;
    if (!LockedPair(shared, [&](DirectPair& slot) {
          if (!slot.Claim(number, generation)) return false;
          fd = fcntl(slot.write_fd, F_DUPFD_CLOEXEC, 0);
          if (fd < 0) return false;
          buffer_ = reinterpret_cast<AHardwareBuffer*>(slot.buffer);
          AHardwareBuffer_acquire(buffer_);
          return true;
        }))
      return false;
    const EGLint attrs[] = {EGL_SYNC_NATIVE_FENCE_FD_ANDROID, fd, EGL_NONE};
    EGLSyncKHR acquire = sync_(display_, EGL_SYNC_NATIVE_FENCE_ANDROID, attrs);
    if (acquire == EGL_NO_SYNC_KHR) {
      close(fd);
      Clear();
      return false;
    }
    // EGL owns the duplicate after successful creation. Queue the wait in
    // the sampling context, not on the CPU or the WVR context.
    const bool ready = wait_(display_, acquire, 0) == EGL_TRUE;
    free_(display_, acquire);
    if (ready && Import(width, height)) return true;
    Clear();
    return false;
  }

  template <class Shared>
  void Finish(Shared* shared, uint64_t number) {
    Phase result = Phase::Rejected;
    int fd = -1;
    if (texture_) {
      result = Phase::Lost;
      if (context_ == eglGetCurrentContext() && display_ == eglGetCurrentDisplay()) {
        EGLSyncKHR release = sync_(display_, EGL_SYNC_NATIVE_FENCE_ANDROID, nullptr);
        if (release != EGL_NO_SYNC_KHR) {
          glFlush();
          fd = export_(display_, release);
          free_(display_, release);
        }
        if (fd >= 0) {
          result = Phase::Released;
        } else {
          glFinish();  // exceptional fallback, never in a successful trial
          if (glGetError() == GL_NO_ERROR) result = Phase::Drained;
        }
      }
      Clear();
    }
    if (!LockedPair(shared, [&](DirectPair& slot) { return slot.Complete(number, result, fd); }) &&
        fd >= 0)
      close(fd);
  }
};
#endif
}  // namespace bitbrowser
