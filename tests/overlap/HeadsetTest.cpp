// SPDX-License-Identifier: MIT
// The shell's own OpenXR files against a stand-in headset that writes down every call.
//   headset today  what the shell asks of a headset in today's way; headset-today.txt is the record.
//                  It was the same before overlapped frames existed, but for the place of a picture that
//                  is shown again or comes late (wolvic 0136): it keeps the one it was drawn for.
//   headset on     random visits with overlapped frames: no frame begun twice, ended twice, left
//                  open, or shown with another's position.
//   headset turn   the wearer recentres at random moments: a picture from before never stands turned.
#include <algorithm>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <jni.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <cinttypes>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <random>

#ifdef OVERLAP_KNOWN
#include "PositionAge.h"
#endif
#include "BitBrowserPerf.h"
#include "BrowserEGLContext.h"
#include "ControllerDelegate.h"
#include "DeviceDelegateOpenXR.h"
#include "HandMeshRenderer.h"
#include "JNIUtil.h"
#include "VRBrowser.h"
#include "vrb/ClassLoaderAndroid.h"
#include "vrb/FileReaderAndroid.h"
#include "vrb/RenderContext.h"

using namespace crow;

// ---- What is written down ----
static bool writing = true;
static void Say(const char* aFormat, ...) {
  if (!writing) return;
  va_list args;
  va_start(args, aFormat);
  std::vprintf(aFormat, args);
  va_end(args);
  std::puts("");
}
[[noreturn]] static void Fail(const char* aWhat) {
  std::printf("FAIL %s\n", aWhat);
  std::exit(1);
}
#define MUST(x, what) do { if (!(x)) Fail(what); } while (0)

static uint64_t heard = 0;  // everything told to the page's side since the last frame
static void Hear(const void* aData, size_t aSize) {
  for (size_t i = 0; i < aSize; ++i) heard = (heard ^ static_cast<const unsigned char*>(aData)[i]) * 1099511628211ull;
}
template <typename... T>
static void Heard(int aWhich, const T&... aWhat) {
  Hear(&aWhich, sizeof aWhich);
  (Hear(&aWhat, sizeof aWhat), ...);
}

// ---- The headset ----
static const XrDuration kPeriod = 13888889;
static struct Headset {
  XrTime now = 1000000000;
  bool running = false, waited = false, begun = false, shouldRender = true, hands = false, far = true;
  int ended = 0;
  std::map<XrSwapchain, bool> held;
  std::deque<XrSessionState> news;
  std::map<uint64_t, std::string> names;
  XrEnvironmentBlendMode blend = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
  XrTime endedAt = 0, locatedAt = 0;
  float endedX = 0;
  bool endedPicture = false;
  bool lost = false;  // tracking: no position of the head, only zeroes
  std::deque<XrTime> turns, turnNews;  // when the wearer recentred, and what isn't told yet
} hs;
static uint64_t next = 100;
template <typename T>
static T Handle() { return reinterpret_cast<T>(++next); }
// Where everything is says at which moment it was asked for.
static int SideOf(XrTime aTime) {
  return std::count_if(hs.turns.begin(), hs.turns.end(), [=](XrTime a) { return a <= aTime; }) % 4;
}
static int SideOf(float aX) { return static_cast<int>(aX) / 1000000; }
static XrPosef PoseAt(XrTime aTime, uint64_t aSpace) {
  return {{0, 0, 0, 1}, {static_cast<float>(aTime / 1000000 % 1000000 + SideOf(aTime) * 1000000), 1.0f + aSpace % 7, 0}};
}
static uint64_t Id(const void* aHandle) { return reinterpret_cast<uint64_t>(aHandle); }

template <typename T>
static XrResult Give(std::initializer_list<T> aAll, uint32_t aSize, uint32_t* aCount, T* a) {
  *aCount = aAll.size();
  if (aSize) std::copy(aAll.begin(), aAll.end(), a);
  return XR_SUCCESS;
}

extern "C" {
XrResult xrWaitFrame(XrSession, const XrFrameWaitInfo*, XrFrameState* aState) {
  MUST(hs.running, "a frame waited for while the session isn't running");
  MUST(!hs.waited, "two frames waited for in a row");
  MUST(!hs.begun, "a frame waited for with the last one still open");
  hs.waited = true;
  hs.now += kPeriod;
  aState->predictedDisplayTime = hs.now + 2 * kPeriod;
  aState->predictedDisplayPeriod = kPeriod;
  aState->shouldRender = hs.shouldRender;
  Say("xrWaitFrame -> %" PRId64 " render %d", aState->predictedDisplayTime, hs.shouldRender);
  return XR_SUCCESS;
}
XrResult xrBeginFrame(XrSession, const XrFrameBeginInfo*) {
  MUST(hs.waited, "a frame begun without waiting");
  MUST(!hs.begun, "a frame begun twice");
  hs.waited = false;
  hs.begun = true;
  Say("xrBeginFrame");
  return XR_SUCCESS;
}
XrResult xrEndFrame(XrSession, const XrFrameEndInfo* aInfo) {
  MUST(hs.begun, "a frame ended twice, or never begun");
  for (const auto& chain : hs.held) MUST(!chain.second, "a frame ended with its picture still held");
  hs.begun = false;
  ++hs.ended;
  hs.endedAt = aInfo->displayTime;
  hs.endedPicture = false;
  Say("xrEndFrame time %" PRId64 " blend %d layers %u", aInfo->displayTime, aInfo->environmentBlendMode, aInfo->layerCount);
  for (uint32_t i = 0; i < aInfo->layerCount; ++i) {
    MUST(aInfo->layers[i]->type == XR_TYPE_COMPOSITION_LAYER_PROJECTION, "a layer nobody made");
    const auto& layer = *reinterpret_cast<const XrCompositionLayerProjection*>(aInfo->layers[i]);
    for (uint32_t v = 0; v < layer.viewCount; ++v) {
      const auto& view = layer.views[v];
      Say("  view %u at %.0f %.2f, fov %.3f %.3f, chain %" PRIu64 " %dx%d", v, view.pose.position.x, view.pose.position.y,
          view.fov.angleLeft, view.fov.angleUp, Id(view.subImage.swapchain), view.subImage.imageRect.extent.width,
          view.subImage.imageRect.extent.height);
      hs.endedPicture = true;
      hs.endedX = view.pose.position.x;
      const auto& turn = view.pose.orientation;
      MUST(turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w == 1, "a frame the headset refuses, with no valid place");
      MUST(view.fov.angleRight > view.fov.angleLeft && view.fov.angleUp > view.fov.angleDown, "a frame drawn for eyes that see nothing");
      MUST(hs.lost || SideOf(hs.endedX) == SideOf(aInfo->displayTime), "after a recentre, a picture left standing turned");
    }
  }
  Say("  told the page's side %016" PRIx64, heard);
  heard = 0;
  return XR_SUCCESS;
}
XrResult xrLocateSpace(XrSpace aSpace, XrSpace aBase, XrTime aTime, XrSpaceLocation* aLocation) {
  // With hands in use the controllers lie still somewhere. Either may have no position further ahead than the frame.
  const bool known = Id(aSpace) < 200 || (!hs.hands && (hs.far || aTime <= hs.now + 2 * kPeriod));
  aLocation->pose = PoseAt(aTime, Id(aSpace));
  aLocation->locationFlags = !known ? 0 : XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT |
                             XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT | XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
  if (hs.lost && Id(aSpace) < 200) *aLocation = {XR_TYPE_SPACE_LOCATION};
  Say("xrLocateSpace %" PRIu64 " in %" PRIu64 " at %" PRId64 " known %d", Id(aSpace), Id(aBase), aTime, known);
  return XR_SUCCESS;
}
XrResult xrLocateViews(XrSession, const XrViewLocateInfo* aInfo, XrViewState* aState, uint32_t aCount, uint32_t* aGot, XrView* aViews) {
  *aGot = 2;
  aState->viewStateFlags = XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT;
  for (uint32_t i = 0; i < aCount; ++i) {
    aViews[i].pose = PoseAt(aInfo->displayTime, i);
    aViews[i].fov = {-0.9f, 0.8f, 0.7f, -0.85f};
  }
  if (hs.lost) {
    aState->viewStateFlags = 0;
    for (uint32_t i = 0; i < aCount; ++i) aViews[i].pose = {}, aViews[i].fov = {};
  } else {
    hs.locatedAt = aInfo->displayTime;
  }
  Say("xrLocateViews in %" PRIu64 " at %" PRId64, Id(aInfo->space), aInfo->displayTime);
  return XR_SUCCESS;
}
XrResult xrSyncActions(XrSession, const XrActionsSyncInfo*) { Say("xrSyncActions"); return XR_SUCCESS; }
XrResult xrAcquireSwapchainImage(XrSwapchain aChain, const XrSwapchainImageAcquireInfo*, uint32_t* aIndex) {
  MUST(hs.begun, "a picture taken outside a frame");
  MUST(!hs.held[aChain], "a picture taken twice");
  hs.held[aChain] = true;
  static std::map<XrSwapchain, uint32_t> turn;
  *aIndex = turn[aChain]++ % 3;
  Say("xrAcquireSwapchainImage %" PRIu64 " -> %u", Id(aChain), *aIndex);
  return XR_SUCCESS;
}
XrResult xrWaitSwapchainImage(XrSwapchain aChain, const XrSwapchainImageWaitInfo*) {
  Say("xrWaitSwapchainImage %" PRIu64, Id(aChain));
  return XR_SUCCESS;
}
XrResult xrReleaseSwapchainImage(XrSwapchain aChain, const XrSwapchainImageReleaseInfo*) {
  MUST(hs.held[aChain], "a picture given back twice");
  hs.held[aChain] = false;
  Say("xrReleaseSwapchainImage %" PRIu64, Id(aChain));
  return XR_SUCCESS;
}
XrResult xrPollEvent(XrInstance, XrEventDataBuffer* aEvent) {
  if (!hs.turnNews.empty()) {
    auto& turn = *reinterpret_cast<XrEventDataReferenceSpaceChangePending*>(aEvent);
    turn = {XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING};
    turn.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    turn.changeTime = hs.turnNews.front();
    hs.turnNews.pop_front();
    return XR_SUCCESS;
  }
  if (hs.news.empty()) return XR_EVENT_UNAVAILABLE;
  auto& event = *reinterpret_cast<XrEventDataSessionStateChanged*>(aEvent);
  event = {XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED};
  event.state = hs.news.front();
  hs.news.pop_front();
  Say("xrPollEvent -> state %d", event.state);
  return XR_SUCCESS;
}
XrResult xrBeginSession(XrSession, const XrSessionBeginInfo*) {
  MUST(!hs.running, "a session begun twice");
  hs.running = true;
  Say("xrBeginSession");
  return XR_SUCCESS;
}
XrResult xrEndSession(XrSession) {
  MUST(hs.running, "a session ended twice");
  MUST(!hs.begun, "a session ended with a frame open");
  hs.running = hs.waited = false;
  Say("xrEndSession");
  return XR_SUCCESS;
}
XrResult xrRequestExitSession(XrSession) { Say("xrRequestExitSession"); return XR_SUCCESS; }

XrResult xrGetActionStatePose(XrSession, const XrActionStateGetInfo*, XrActionStatePose* a) { a->isActive = XR_TRUE; return XR_SUCCESS; }
XrResult xrGetActionStateBoolean(XrSession, const XrActionStateGetInfo*, XrActionStateBoolean* a) {
  a->isActive = XR_TRUE;
  a->currentState = hs.now / kPeriod % 7 == 0;
  return XR_SUCCESS;
}
XrResult xrGetActionStateFloat(XrSession, const XrActionStateGetInfo*, XrActionStateFloat* a) {
  a->isActive = XR_TRUE;
  a->currentState = (hs.now / kPeriod % 10) / 10.0f;
  return XR_SUCCESS;
}
XrResult xrGetActionStateVector2f(XrSession, const XrActionStateGetInfo*, XrActionStateVector2f* a) { a->isActive = XR_TRUE; return XR_SUCCESS; }
XrResult xrApplyHapticFeedback(XrSession, const XrHapticActionInfo*, const XrHapticBaseHeader*) { return XR_SUCCESS; }
XrResult xrStopHapticFeedback(XrSession, const XrHapticActionInfo*) { return XR_SUCCESS; }

// ---- Starting up: nothing of this is written down ----
XrResult xrStringToPath(XrInstance, const char* aName, XrPath* aPath) {
  for (const auto& name : hs.names) if (name.second == aName) return *aPath = name.first, XR_SUCCESS;
  hs.names[*aPath = ++next] = aName;
  return XR_SUCCESS;
}
XrResult xrPathToString(XrInstance, XrPath aPath, uint32_t aSize, uint32_t* aLength, char* aName) {
  const std::string& name = hs.names[aPath];
  *aLength = name.size() + 1;
  if (aName && aSize >= *aLength) std::memcpy(aName, name.c_str(), *aLength);
  return XR_SUCCESS;
}
XrResult xrGetCurrentInteractionProfile(XrSession, XrPath, XrInteractionProfileState* a) {
  return xrStringToPath(nullptr, "/interaction_profiles/oculus/touch_controller", &a->interactionProfile);
}
XrResult xrSuggestInteractionProfileBindings(XrInstance, const XrInteractionProfileSuggestedBinding*) { return XR_SUCCESS; }
XrResult xrAttachSessionActionSets(XrSession, const XrSessionActionSetsAttachInfo*) { return XR_SUCCESS; }
XrResult xrCreateActionSet(XrInstance, const XrActionSetCreateInfo*, XrActionSet* a) { *a = Handle<XrActionSet>(); return XR_SUCCESS; }
XrResult xrCreateAction(XrActionSet, const XrActionCreateInfo*, XrAction* a) { *a = Handle<XrAction>(); return XR_SUCCESS; }
XrResult xrCreateActionSpace(XrSession, const XrActionSpaceCreateInfo*, XrSpace* a) {
  if (next < 200) next = 200;
  *a = Handle<XrSpace>();
  return XR_SUCCESS;
}
XrResult xrCreateReferenceSpace(XrSession, const XrReferenceSpaceCreateInfo*, XrSpace* a) {
  static uint64_t space = 10;  // below 200: the head's own
  *a = reinterpret_cast<XrSpace>(++space);
  return XR_SUCCESS;
}
XrResult xrCreateInstance(const XrInstanceCreateInfo*, XrInstance* a) { *a = Handle<XrInstance>(); return XR_SUCCESS; }
XrResult xrCreateSession(XrInstance, const XrSessionCreateInfo*, XrSession* a) { *a = Handle<XrSession>(); return XR_SUCCESS; }
XrResult xrCreateSwapchain(XrSession, const XrSwapchainCreateInfo* aInfo, XrSwapchain* a) {
  *a = Handle<XrSwapchain>();
  Say("xrCreateSwapchain %" PRIu64 " %ux%u samples %u", Id(*a), aInfo->width, aInfo->height, aInfo->sampleCount);
  return XR_SUCCESS;
}
XrResult xrDestroySwapchain(XrSwapchain a) {
  MUST(!hs.held[a], "a held picture's queue destroyed");
  Say("xrDestroySwapchain %" PRIu64, Id(a));
  return XR_SUCCESS;
}
XrResult xrDestroyActionSet(XrActionSet) { return XR_SUCCESS; }
XrResult xrDestroySpace(XrSpace) { return XR_SUCCESS; }
XrResult xrDestroySession(XrSession) { return XR_SUCCESS; }
XrResult xrDestroyInstance(XrInstance) { return XR_SUCCESS; }
XrResult xrGetSystem(XrInstance, const XrSystemGetInfo*, XrSystemId* a) { *a = 1; return XR_SUCCESS; }
XrResult xrGetInstanceProperties(XrInstance, XrInstanceProperties* a) { std::strcpy(a->runtimeName, "stand-in"); return XR_SUCCESS; }
XrResult xrGetSystemProperties(XrInstance, XrSystemId, XrSystemProperties* a) {
  std::strcpy(a->systemName, "stand-in");
  a->graphicsProperties.maxLayerCount = 16;
  a->trackingProperties.positionTracking = a->trackingProperties.orientationTracking = XR_TRUE;
  for (auto* n = static_cast<XrBaseOutStructure*>(a->next); n; n = n->next) {
    if (n->type == XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT)
      reinterpret_cast<XrSystemHandTrackingPropertiesEXT*>(n)->supportsHandTracking = XR_TRUE;
  }
  return XR_SUCCESS;
}
XrResult xrEnumerateApiLayerProperties(uint32_t, uint32_t* aCount, XrApiLayerProperties*) { *aCount = 0; return XR_SUCCESS; }
XrResult xrEnumerateInstanceExtensionProperties(const char*, uint32_t aSize, uint32_t* aCount, XrExtensionProperties* a) {
  const char* have[] = {XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME, XR_EXT_HAND_TRACKING_EXTENSION_NAME,
                        XR_FB_HAND_TRACKING_AIM_EXTENSION_NAME, XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME,
                        XR_EXT_PERFORMANCE_SETTINGS_EXTENSION_NAME};
  *aCount = std::size(have);
  for (uint32_t i = 0; i < aSize; ++i) std::strcpy(a[i].extensionName, have[i]);
  return XR_SUCCESS;
}
XrResult xrEnumerateEnvironmentBlendModes(XrInstance, XrSystemId, XrViewConfigurationType, uint32_t s, uint32_t* c, XrEnvironmentBlendMode* a) {
  return Give({XR_ENVIRONMENT_BLEND_MODE_OPAQUE, XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND}, s, c, a);
}
XrResult xrEnumerateReferenceSpaces(XrSession, uint32_t s, uint32_t* c, XrReferenceSpaceType* a) {
  return Give({XR_REFERENCE_SPACE_TYPE_VIEW, XR_REFERENCE_SPACE_TYPE_LOCAL, XR_REFERENCE_SPACE_TYPE_STAGE}, s, c, a);
}
XrResult xrEnumerateSwapchainFormats(XrSession, uint32_t s, uint32_t* c, int64_t* a) {
  return Give({int64_t(GL_SRGB8_ALPHA8), int64_t(GL_RGBA8)}, s, c, a);
}
XrResult xrEnumerateSwapchainImages(XrSwapchain, uint32_t s, uint32_t* c, XrSwapchainImageBaseHeader* a) {
  *c = 3;
  for (uint32_t i = 0; i < s; ++i) reinterpret_cast<XrSwapchainImageOpenGLESKHR*>(a)[i].image = i + 1;
  return XR_SUCCESS;
}
XrResult xrEnumerateViewConfigurationViews(XrInstance, XrSystemId, XrViewConfigurationType, uint32_t s, uint32_t* c, XrViewConfigurationView* a) {
  *c = 2;
  for (uint32_t i = 0; i < s; ++i) {
    a[i].recommendedImageRectWidth = 1680;
    a[i].recommendedImageRectHeight = 1760;
    a[i].recommendedSwapchainSampleCount = 1;
  }
  return XR_SUCCESS;
}
static XrResult Requirements(XrInstance, XrSystemId, XrGraphicsRequirementsOpenGLESKHR* a) {
  a->minApiVersionSupported = XR_MAKE_VERSION(3, 0, 0);
  return XR_SUCCESS;
}
static XrResult Rates(XrSession, uint32_t s, uint32_t* c, float* a) { return Give({72.0f, 90.0f}, s, c, a); }
static XrResult AskRate(XrSession, float aRate) { Say("xrRequestDisplayRefreshRateFB %.0f", aRate); return XR_SUCCESS; }
static XrResult Level(XrSession, XrPerfSettingsDomainEXT aDomain, XrPerfSettingsLevelEXT aLevel) {
  Say("xrPerfSettingsSetPerformanceLevelEXT %d %d", aDomain, aLevel);
  return XR_SUCCESS;
}
static XrResult MakeTracker(XrSession, const XrHandTrackerCreateInfoEXT*, XrHandTrackerEXT* a) { *a = Handle<XrHandTrackerEXT>(); return XR_SUCCESS; }
static XrResult DropTracker(XrHandTrackerEXT) { return XR_SUCCESS; }
static XrResult Joints(XrHandTrackerEXT, const XrHandJointsLocateInfoEXT* aInfo, XrHandJointLocationsEXT* a) {
  const bool known = hs.far || aInfo->time <= hs.now + 2 * kPeriod;
  a->isActive = hs.hands && known;
  for (uint32_t i = 0; i < a->jointCount; ++i) {
    a->jointLocations[i].locationFlags = a->isActive ? 15 : 0;
    a->jointLocations[i].pose = PoseAt(aInfo->time, i);
    a->jointLocations[i].radius = 0.01f;
  }
  Say("xrLocateHandJointsEXT at %" PRId64 " known %d", aInfo->time, a->isActive);
  return XR_SUCCESS;
}
static XrResult Nothing() { return XR_SUCCESS; }
XrResult xrGetInstanceProcAddr(XrInstance, const char* aName, PFN_xrVoidFunction* a) {
  static const std::map<std::string, PFN_xrVoidFunction> all = {
      {"xrGetOpenGLESGraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction>(Requirements)},
      {"xrEnumerateDisplayRefreshRatesFB", reinterpret_cast<PFN_xrVoidFunction>(Rates)},
      {"xrRequestDisplayRefreshRateFB", reinterpret_cast<PFN_xrVoidFunction>(AskRate)},
      {"xrPerfSettingsSetPerformanceLevelEXT", reinterpret_cast<PFN_xrVoidFunction>(Level)},
      {"xrCreateHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction>(MakeTracker)},
      {"xrDestroyHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction>(DropTracker)},
      {"xrLocateHandJointsEXT", reinterpret_cast<PFN_xrVoidFunction>(Joints)}};
  const auto found = all.find(aName);
  *a = found == all.end() ? reinterpret_cast<PFN_xrVoidFunction>(Nothing) : found->second;
  return XR_SUCCESS;
}

// ---- No graphics chip: it says yes ----
EGLContext eglGetCurrentContext() { return reinterpret_cast<EGLContext>(1); }
void glGetIntegerv(GLenum aName, GLint* a) { *a = aName == GL_MAJOR_VERSION ? 3 : 0; }
GLenum glGetError() { return GL_NO_ERROR; }
GLenum glCheckFramebufferStatus(GLenum) { return GL_FRAMEBUFFER_COMPLETE; }
void glGenFramebuffers(GLsizei n, GLuint* a) { while (n--) a[n] = 1; }
void glGenRenderbuffers(GLsizei n, GLuint* a) { while (n--) a[n] = 1; }
void glGenTextures(GLsizei n, GLuint* a) { while (n--) a[n] = 1; }
void glDeleteFramebuffers(GLsizei, const GLuint*) {}
void glDeleteRenderbuffers(GLsizei, const GLuint*) {}
void glDeleteTextures(GLsizei, const GLuint*) {}
void glBindFramebuffer(GLenum, GLuint) {}
void glBindRenderbuffer(GLenum, GLuint) {}
void glBindTexture(GLenum, GLuint) {}
void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint) {}
void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint) {}
void glRenderbufferStorage(GLenum, GLenum, GLsizei, GLsizei) {}
void glTexParameteri(GLenum, GLenum, GLint) {}
void glViewport(GLint, GLint, GLsizei, GLsizei) {}
void glClear(GLbitfield) {}
void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat) {}
void glDisable(GLenum) {}
void glEnable(GLenum) {}
}  // extern "C"

// ---- The rest of the app ----
namespace crow {
bool BitBrowserPerf::Wanted() { return false; }
void BitBrowserPerf::SetPeriod(int64_t) {}
int64_t BitBrowserPerf::Now() { return hs.now; }
void VRBrowser::OnAppFocusChanged(bool aFocused) { Say("the app hears: focus %d", aFocused); }
void VRBrowser::OnControllersAvailable() {}
void VRBrowser::SetHandTrackingSupported(bool) {}
void VRBrowser::SetEyeTrackingSupported(bool) {}
HandMeshRendererPtr HandMeshRendererSkinned::Create(vrb::CreationContextPtr&) { return nullptr; }
BrowserEGLContext::BrowserEGLContext()
    : mMajorVersion(3), mMinorVersion(0), mDisplay(nullptr), mConfig(nullptr), mSurface(nullptr),
      mContext(reinterpret_cast<EGLContext>(1)), mNativeWindow(nullptr) {}
}  // namespace crow

// No files are read here.
vrb::ClassLoaderAndroidPtr vrb::ClassLoaderAndroid::Create() { return nullptr; }
vrb::FileReaderAndroidPtr vrb::FileReaderAndroid::Create() { return nullptr; }

struct Page : ImmersiveDisplay {
  void SetDeviceName(const std::string&) override {}
  void SetCapabilityFlags(const device::CapabilityFlags a) override { Heard(1, a); }
  void SetFieldOfView(const device::Eye e, const double l, const double r, const double t, const double b) override { Heard(2, e, l, r, t, b); }
  void SetEyeOffset(const device::Eye, const float, const float, const float) override {}
  void SetEyeTransform(const device::Eye e, const vrb::Matrix& a) override { Heard(3, e); Hear(a.Data(), 64); }
  void SetEyeResolution(const int32_t w, const int32_t h) override { Heard(4, w, h); }
  void SetNativeFramebufferScaleFactor(const float) override {}
  void SetStageSize(const float, const float) override {}
  void SetSittingToStandingTransform(const vrb::Matrix& a) override { Heard(5); Hear(a.Data(), 64); }
  void CompleteEnumeration() override {}
  void SetBlendModes(std::vector<device::BlendMode>) override {}
};

struct Hands : ControllerDelegate {
  Hands() {}
  uint32_t count = 0;
  void CreateController(const int32_t, const int32_t, const std::string&) override { ++count; }
  void CreateController(const int32_t, const int32_t, const std::string&, const vrb::Matrix&) override { ++count; }
  void SetImmersiveBeamTransform(const int32_t i, const vrb::Matrix& a) override { Heard(10, i); Hear(a.Data(), 64); }
  void SetBeamTransform(const int32_t i, const vrb::Matrix& a) override { Heard(11, i); Hear(a.Data(), 64); }
  void SetFocused(const int32_t i) override { Heard(12, i); }
  void DestroyController(const int32_t) override {}
  uint32_t GetControllerCount() override { return count; }
  void SetCapabilityFlags(const int32_t i, const device::CapabilityFlags a) override { Heard(13, i, a); }
  void SetEnabled(const int32_t i, const bool a) override { Heard(14, i, a); }
  void SetControllerType(const int32_t i, device::DeviceType a) override { Heard(15, i, a); }
  void SetTargetRayMode(const int32_t i, device::TargetRayMode a) override { Heard(16, i, a); }
  void SetTransform(const int32_t i, const vrb::Matrix& a) override { Heard(17, i); Hear(a.Data(), 64); }
  void TranslateTransform(const int32_t i, const vrb::Vector& a) override { Heard(18, i, a.x(), a.y(), a.z()); }
  void SetButtonCount(const int32_t i, const uint32_t a) override { Heard(19, i, a); }
  void SetButtonState(const int32_t i, const Button b, const int32_t n, const bool p, const bool t, const float v) override { Heard(20, i, b, n, p, t, v); }
  void SetAxes(const int32_t i, const float* a, const uint32_t n) override { Heard(21, i); Hear(a, n * sizeof(float)); }
  void SetHapticCount(const int32_t i, const uint32_t a) override { Heard(22, i, a); }
  uint32_t GetHapticCount(const int32_t) override { return 0; }
  void SetHapticFeedback(const int32_t, const uint64_t, const float, const float) override {}
  void GetHapticFeedback(const int32_t, uint64_t& f, float& d, float& p) override { f = 0; d = p = 0; }
  void SetSelectActionStart(const int32_t i) override { Heard(23, i); }
  void SetSelectActionStop(const int32_t i) override { Heard(24, i); }
  void SetSqueezeActionStart(const int32_t i) override { Heard(25, i); }
  void SetSqueezeActionStop(const int32_t i) override { Heard(26, i); }
  void SetLeftHanded(const int32_t i, const bool a) override { Heard(27, i, a); }
  void SetTouchPosition(const int32_t i, const float x, const float y) override { Heard(28, i, x, y); }
  void EndTouch(const int32_t i) override { Heard(29, i); }
  void SetScrolledDelta(const int32_t i, const float x, const float y) override { Heard(30, i, x, y); }
  void SetBatteryLevel(const int32_t i, const int32_t a) override { Heard(31, i, a); }
  bool IsVisible() const override { return true; }
  void SetVisible(const bool a) override { Heard(32, a); }
  void SetGazeModeIndex(const int32_t i) override { Heard(33, i); }
  void SetHandJointLocations(const int32_t i, std::vector<vrb::Matrix> a, std::vector<float> r) override {
    Heard(34, i);
    for (const auto& joint : a) Hear(joint.Data(), 64);
    Hear(r.data(), r.size() * sizeof(float));
  }
  void SetAimEnabled(const int32_t i, bool a) override { Heard(35, i, a); }
  void SetHandActionEnabled(const int32_t i, bool a) override { Heard(36, i, a); }
  void SetMode(const int32_t i, ControllerMode a) override { Heard(37, i, a); }
  void SetSelectFactor(const int32_t i, float a) override { Heard(38, i, a); }
};

// ---- The frame loop, in BrowserWorld's order ----
static DeviceDelegateOpenXRPtr device_;
using Mode = DeviceDelegate::FramePrediction;
using End = DeviceDelegate::FrameEndMode;
static BrowserEGLContext egl;

static void Draw() {
  device_->BindEye(device::Eye::Left);
  device_->BindEye(device::Eye::Right);
}
// Today's way: a picture is shown where it was drawn for, and stays there when it is shown again.
struct Spot { bool known = false; float x = 0, head = 0; };
static Spot newest, held, drawn;  // told to the page last; what the page holds; of the last picture
static void MustBeAt(const Spot& aSpot) {
  if (SideOf(aSpot.x) != SideOf(hs.endedAt)) return;  // from before a recentre: it can't stay there
  MUST(!hs.endedPicture || !aSpot.known || hs.endedX == aSpot.x, "today's way, a picture shown with another's position");
}
static void Located() {
  if (device_->ShouldRender() && !hs.lost) newest = {true, PoseAt(hs.locatedAt, 0).position.x, device_->GetHeadTransform().GetTranslation().x()};
}
static void SetMode(device::RenderMode aMode) {
  device_->SetRenderMode(aMode);
  held = drawn = {};
}
static void Menu() {
  device_->ProcessEvents();
  if (!device_->IsInVRMode()) return;
  device_->StartFrame(Mode::NO_FRAME_AHEAD);
  if (device_->ShouldRender()) Draw();
  Located();
  device_->EndFrame(End::APPLY);
  MustBeAt(newest);
  if (device_->ShouldRender()) drawn = newest;
  held = newest;
}
// One round of a world, today's way. No picture: the page skipped, or doesn't answer.
static bool skips = false;  // no picture because the page drew nothing, not because it is late
static std::vector<int64_t> ages;  // of every new picture shown, either way
static int64_t pageHas = 0;        // when today's page got its position. 0: not known
static void World(bool aPicture) {
#ifdef OVERLAP_KNOWN
  using Page = PositionAge::Page;  // as TickImmersive says it, after its wait
  PositionAge::Get().Round(aPicture ? Page::Handed : skips ? Page::Skipped : Page::Late);
#endif
  device_->ProcessEvents();
  if (!device_->IsInVRMode()) return;
  device_->StartFrame(Mode::ONE_FRAME_AHEAD);
  const bool show = aPicture && device_->ShouldRender();
  Located();
#ifdef OVERLAP_KNOWN
  if (show) device_->PlaceForPagePicture();
  MUST(!show || !held.known || SideOf(held.x) != SideOf(newest.x) || device_->GetHeadTransform().GetTranslation().x() == held.head,
       "today's way, the badge drawn for another position than the picture's");
#endif
  if (show) Draw();
  device_->EndFrame(show ? End::APPLY : End::DISCARD);
#ifdef OVERLAP_KNOWN
  MustBeAt(show ? held : drawn);
#endif
  if (show) drawn = {true, hs.endedX, 0};
  if (aPicture || skips) held = newest;
  if (show && pageHas) ages.push_back(hs.now + 2 * kPeriod - pageHas);
  if (aPicture && device_->ShouldRender()) pageHas = hs.now;
  if (!aPicture && skips) pageHas = 0;
}
// The loading screen, today's way.
static void Loading() {
  device_->ProcessEvents();
  if (!device_->IsInVRMode()) return;
#ifdef OVERLAP_KNOWN
  PositionAge::Get().Round(PositionAge::Page::Skipped);
#endif
  pageHas = 0;
  device_->StartFrame(Mode::NO_FRAME_AHEAD);
  if (device_->ShouldRender()) Draw();
  Located();
  device_->EndFrame(End::APPLY);
  MustBeAt(newest);
  if (device_->ShouldRender()) drawn = newest;
  held = newest;
}
static void FocusLost() {
  hs.news.insert(hs.news.end(), {XR_SESSION_STATE_VISIBLE, XR_SESSION_STATE_SYNCHRONIZED});
}
static void FocusBack() {
  hs.news.insert(hs.news.end(), {XR_SESSION_STATE_VISIBLE, XR_SESSION_STATE_FOCUSED});
}
static void HeadsetOff() {
  hs.news.insert(hs.news.end(), {XR_SESSION_STATE_VISIBLE, XR_SESSION_STATE_SYNCHRONIZED, XR_SESSION_STATE_STOPPING, XR_SESSION_STATE_IDLE});
}
static void HeadsetOn() {
  hs.news.insert(hs.news.end(), {XR_SESSION_STATE_READY, XR_SESSION_STATE_SYNCHRONIZED, XR_SESSION_STATE_VISIBLE, XR_SESSION_STATE_FOCUSED});
}

static void Today() {
  for (int visit = 0; visit < 3; ++visit) {
    Say("== visit %d: the menu", visit);
    hs.hands = visit == 1;
    for (int i = 0; i < 5; ++i) Menu();
    Say("== entering a world");
    SetMode(device::RenderMode::Immersive);
    for (int i = 0; i < 4; ++i) Loading();
    for (int i = 0; i < 20; ++i) World(true);
    Say("== frames the page skips");
    for (int i = 0; i < 12; ++i) {
      skips = i % 3 == 0;
      World(!skips);
    }
    skips = false;
    Say("== hands with no position a refresh ahead");
    hs.far = false;
    for (int i = 0; i < 4; ++i) World(true);
    hs.far = true;
    for (int i = 0; i < 14; ++i) World(true);
    Say("== focus lost, and back");
    FocusLost();
    for (int i = 0; i < 4; ++i) World(true);
    FocusBack();
    for (int i = 0; i < 4; ++i) World(true);
    Say("== told not to draw");
    hs.shouldRender = false;
    for (int i = 0; i < 4; ++i) World(true);
    hs.shouldRender = true;
    for (int i = 0; i < 4; ++i) World(true);
    Say("== the headset taken off, and put on");
    HeadsetOff();
    for (int i = 0; i < 3; ++i) World(true);
    HeadsetOn();
    for (int i = 0; i < 4; ++i) World(true);
    Say("== the page stops answering");
    for (int i = 0; i < 10; ++i) World(false);
    Say("== and answers again, twice late");
    for (int i = 0; i < 12; ++i) World(i % 4 != 2);
    Say("== a loading door over it");
    for (int i = 0; i < 4; ++i) Loading();
    Say("== leaving the world");
    SetMode(device::RenderMode::StandAlone);
  }
  for (int i = 0; i < 3; ++i) Menu();
}

#ifdef OVERLAP_KNOWN
static std::mt19937 random_(20261222);
static bool Chance(int aPercent) { return static_cast<int>(random_() % 100) < aPercent; }

static uint64_t wish = 0;
struct Placed { uint64_t number; float x, head; int64_t taken; };
static std::deque<Placed> drawing;  // answered, and not shown yet
static float HeadX() { return device_->GetHeadTransform().GetTranslation().x(); }
static void Answer(int aPercent) {
  if (drawing.size() < 2 && Chance(aPercent) && device_->LocateOverlapped(wish + 1)) {
    if (!hs.lost) newest = {true, PoseAt(hs.locatedAt, 0).position.x, HeadX()};
    drawing.push_back({++wish, newest.x, newest.head, hs.now});
  }
}
static int shown = 0;

static bool Overlapped(bool aAnswers) {
  pageHas = 0;
  device_->ProcessEvents();
  if (!device_->IsInVRMode()) {
    drawing.clear();
    return false;
  }
  const bool picture = aAnswers && !drawing.empty() && Chance(80);
  Answer(60);
  device_->StartOverlappedFrame();
  bool show = false;
  Placed which;
  if (picture) {
    which = drawing.front();
    drawing.pop_front();
  }
  Answer(60);  // a wish that came during the headset's wait, as TickOverlapped answers it
  if (picture && device_->ShouldRender()) {
    show = device_->ShowOverlapped(which.number);
    MUST(show, "a picture's position was forgotten");
    MUST(HeadX() == which.head, "the badge drawn for another position than the picture's");
  }
  if (show) Draw();
  const int before = hs.ended;
  device_->EndFrame(show ? End::APPLY : End::DISCARD);
  MUST(hs.ended == before + 1, "a round didn't end its frame once");
  MUST(hs.endedAt == hs.now + 2 * kPeriod, "a frame ended for another round's time");
  MUST(hs.endedPicture == device_->ShouldRender(), "a frame without its picture");
  if (show) {
    MUST(hs.endedX == which.x || SideOf(which.x) != SideOf(hs.endedAt), "a picture shown with another's position");
    drawn = {true, hs.endedX, which.head};
    ages.push_back(hs.now + 2 * kPeriod - which.taken);
    ++shown;
  }
  held = newest;
  return true;
}

static void Ages(const char* aWhen) {
  int32_t middle = 0, high = 0, average = 0;
  MUST(PositionAge::Get().Stop(middle, high, average), "no position age");
  int64_t sum = 0;
  for (int64_t age : ages) sum += age;
  std::sort(ages.begin(), ages.end());
  MUST(average == sum / static_cast<int64_t>(ages.size()) / 10000, "another average age than the pictures'");
  MUST(middle == ages[(ages.size() * 50 + 99) / 100 - 1] / 10000 && high == ages[(ages.size() * 95 + 99) / 100 - 1] / 10000,
       "another position age than the pictures'");
  std::printf("ok   %s, positions are %.1f ms old when shown, 95 in 100 under %.1f, %.1f on average, by the stand-in's clock\n", aWhen,
              middle / 100.0, high / 100.0, average / 100.0);
  ages.clear();
}

static void On() {
  // Today's way: a picture is drawn for the position of the round before it.
  Menu();
  SetMode(device::RenderMode::Immersive);
  World(true);
  PositionAge::Get().Start();
  // Or of an older round, when it was slow and rounds went by without it.
  ages.clear();
  for (int i = 0; i < 400; ++i) {
    skips = i % 50 < 2;
    World(i % 5 > 1);
  }
  skips = false;
  Ages("switched off");
  PositionAge::Get().Start();
  ages.clear();
  int rounds = 0;
  for (int visit = 0; visit < 300; ++visit) {
    hs.hands = Chance(50);
    for (int i = random_() % 4; i > 0; --i) Menu();
    SetMode(device::RenderMode::Immersive);
    for (int i = random_() % 3; i >= 0; --i) Loading();
    for (int part = random_() % 8; part >= 0; --part) {
      bool answers = true, off = false, away = false;
      switch (random_() % 8) {
        case 0: answers = false; break;                     // the page stops answering
        case 1: hs.shouldRender = false; break;             // told not to draw
        case 2: FocusLost(); away = true; break;            // focus lost
        case 3: HeadsetOff(); off = true; break;            // the headset taken off
        case 4: hs.far = false; break;                      // hands not known far ahead
        case 5: drawing.clear(); for (int i = 0; i < 3; ++i) Chance(50) ? Loading() : World(Chance(70)); break;  // a door or a menu
        default: break;
      }
      for (int i = random_() % 15; i >= 0; --i) rounds += Overlapped(answers);
      hs.shouldRender = hs.far = true;
      if (away) FocusBack();
      if (off) HeadsetOn();
      for (int i = random_() % 6; i >= 0; --i) rounds += Overlapped(true);
    }
    // Leaving: today's way again, with whatever was still being drawn.
    drawing.clear();
    MUST(!hs.begun && !hs.waited, "a frame left open");
    if (Chance(50)) World(Chance(50));
    SetMode(device::RenderMode::StandAlone);
    Menu();
    MUST(!hs.begun && !hs.waited, "a frame left open");
  }
  Ages("switched on");
  MUST(shown > 5000, "hardly any picture was shown");
  std::printf("ok   switched on, %d rounds of a stand-in headset, %d pictures each with their own position\n", rounds, shown);
}

static void Turn() {
  // Told at once, for a moment up to three refreshes ahead.
  hs.turns.push_back(hs.now + (random_() % 5) * kPeriod + kPeriod / 2);
  hs.turnNews.push_back(hs.turns.back());
}
static void Turned() {
  int turns = 0, twice = 0, losses = 0;
  // The headset has never had a place yet when BitBrowser starts, nor when a world does.
  hs.lost = true;
  for (int i = 0; i < 3; ++i) Menu();
  SetMode(device::RenderMode::Immersive);
  for (int i = 0; i < 3; ++i) Loading();
  for (int i = 0; i < 6; ++i) World(i % 2);
  for (int i = 0; i < 6; ++i) Overlapped(i % 2);
  drawing.clear();
  SetMode(device::RenderMode::StandAlone);
  hs.lost = false;
  Menu();
  for (int visit = 0; visit < 300; ++visit) {
    for (int i = random_() % 3; i > 0; --i) Menu();
    SetMode(device::RenderMode::Immersive);
    for (int i = random_() % 3; i >= 0; --i) Loading();
    for (int part = random_() % 6; part >= 0; --part) {
      const bool overlapped = Chance(50), answers = Chance(60);
      drawing.clear();
      for (int i = 0; i < 6; ++i) overlapped ? (void) Overlapped(true) : World(true);
      if (Chance(70)) Turn(), ++turns;
      const int again = Chance(40) ? static_cast<int>(random_() % 8) : 12;  // a second time, in the same stall
      const int lost = Chance(40) ? static_cast<int>(random_() % 12) : 12;  // for three rounds, or not at all
      for (int i = 0; i < 12; ++i) {
        hs.lost = i >= lost && i < lost + 3;
        losses += i == lost;
        if (i == again) Turn(), ++turns, ++twice;
        skips = !overlapped && Chance(20);
        overlapped ? (void) Overlapped(answers) : World(!skips && (answers || i % 5 == 4));
      }
      skips = hs.lost = false;
      for (int i = 0; i < 4; ++i) overlapped ? (void) Overlapped(true) : World(true);
    }
    drawing.clear();
    SetMode(device::RenderMode::StandAlone);
    Menu();
  }
  std::printf("ok   the wearer recentres %d times, %d of them soon after another, and tracking is lost %d times and before\n"
              "     the first place: no picture is left standing turned, and no frame goes out without a valid place\n", turns, twice, losses);
}
#endif

int main(int argc, char** argv) {
  const bool turn = argc > 1 && !std::strcmp(argv[1], "turn");
  const bool on = turn || (argc > 1 && !std::strcmp(argv[1], "on"));
  writing = !on;
  static JNINativeInterface functions = {};
  functions.NewGlobalRef = [](JNIEnv*, jobject a) { return a; };
  static JNIEnv env;
  env.functions = &functions;
  static JavaContext java;
  java.env = &env;
  vrb::RenderContextPtr context = vrb::RenderContext::Create();
  device_ = DeviceDelegateOpenXR::Create(context, &java);
  device_->RegisterImmersiveDisplay(std::make_shared<Page>());
  ControllerDelegatePtr hands = std::make_shared<Hands>();
  device_->SetControllerDelegate(hands);
  HeadsetOn();
  hs.news.push_front(XR_SESSION_STATE_IDLE);
  device_->EnterVR(egl);
#ifdef OVERLAP_KNOWN
  if (on) {
    turn ? Turned() : On();
    std::fflush(stdout);
    std::_Exit(0);
  }
#endif
  Today();
  std::fflush(stdout);
  std::_Exit(0);
}
