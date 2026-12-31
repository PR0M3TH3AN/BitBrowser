// A stand-in for Chromium's, for AnswerTest.cpp only.
#pragma once
#include "angle_gl.h"
#define GL_BINDING_CALL
namespace gl {
struct GLApi {
  virtual ~GLApi() = default;
  virtual GLenum glGetErrorFn() = 0;
  virtual void glGetIntegervFn(GLenum, GLint*) = 0;
  virtual void glGetTexParameterivFn(GLenum, GLenum, GLint*) = 0;
  virtual void glTexParameteriFn(GLenum, GLenum, GLint) = 0;
  virtual void glTexParameterfFn(GLenum, GLenum, GLfloat) = 0;
};
void* GetGLProcAddress(const char* name);
}
