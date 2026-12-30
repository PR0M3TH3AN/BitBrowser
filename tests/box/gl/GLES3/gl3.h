// SPDX-License-Identifier: MIT
// Just enough of GL for GlanceTest.cpp, which answers for it.
#pragma once
#include <cstddef>
#include <cstdint>
using GLuint = unsigned;
using GLenum = unsigned;
using GLint = int;
using GLsizei = int;
using GLsizeiptr = long;
using GLintptr = long;
using GLbitfield = unsigned;
using GLsync = void*;
using GLuint64 = uint64_t;
using GLboolean = unsigned char;
enum : GLenum {
  GL_NO_ERROR = 0,
  GL_TIMEOUT_EXPIRED = 1,
  GL_WAIT_FAILED = 2,
  GL_ALREADY_SIGNALED = 3,
  GL_PIXEL_PACK_BUFFER = 4,
  GL_STREAM_READ = 5,
  GL_RGBA = 6,
  GL_UNSIGNED_BYTE = 7,
  GL_SYNC_GPU_COMMANDS_COMPLETE = 8,
  GL_MAP_READ_BIT = 9
};
namespace gl {
extern uint8_t buf[36], alpha;
extern int reads, errors;
extern bool refuse;
}  // namespace gl
void glGenBuffers(int, GLuint*);
void glBindBuffer(GLenum, GLuint);
void glBufferData(GLenum, GLsizeiptr, const void*, GLenum);
void glReadPixels(int, int, int, int, GLenum, GLenum, void*);
GLsync glFenceSync(GLenum, GLbitfield);
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64);
void glDeleteSync(GLsync);
void glDeleteBuffers(int, const GLuint*);
void* glMapBufferRange(GLenum, GLintptr, GLsizeiptr, GLbitfield);
GLboolean glUnmapBuffer(GLenum);
GLenum glGetError();
