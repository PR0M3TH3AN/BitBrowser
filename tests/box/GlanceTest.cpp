// SPDX-License-Identifier: MIT
// Whether EyeGlance.h tells a see-through picture, one that covers everything, and one it could not look at
// apart.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "EyeGlance.h"
namespace gl {
uint8_t buf[36], alpha = 0;
int reads = 0, errors = 0;
bool refuse = false;
}  // namespace gl
void glGenBuffers(int, GLuint* b) { *b = 1; }
void glBindBuffer(GLenum, GLuint) {}
void glBufferData(GLenum, GLsizeiptr n, const void* p, GLenum) {
  if (p)
    memcpy(gl::buf, p, n);
  else
    memset(gl::buf, 255, n);
}
void glReadPixels(int, int, int, int, GLenum, GLenum, void* o) {
  ++gl::reads;
  if (gl::refuse) {
    ++gl::errors;
    return;
  }
  gl::buf[(intptr_t)o + 3] = gl::alpha;
}
GLsync glFenceSync(GLenum, GLbitfield) { return (void*)1; }
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64) { return GL_ALREADY_SIGNALED; }
void glDeleteSync(GLsync) {}
void glDeleteBuffers(int, const GLuint*) {}
void* glMapBufferRange(GLenum, GLintptr, GLsizeiptr, GLbitfield) { return gl::buf; }
GLboolean glUnmapBuffer(GLenum) { return 1; }
GLenum glGetError() {
  if (!gl::errors) return 0;
  gl::errors = gl::errors > 100 ? gl::errors : 0;
  return 1;
}
#define IS(x)                                     \
  if (!(x)) {                                     \
    printf("failed: %s line %d\n", #x, __LINE__); \
    return 1;                                     \
  }
int main() {
  crow::EyeGlance g;
  auto go = [&] {
    for (int i = 0; i < 80; ++i) g.Look(1000, 1000);
  };
  gl::errors = 1;
  go();
  IS(!g.Hidden() && !g.Blind() && gl::reads == 18);
  gl::alpha = 255;
  go();
  IS(g.Hidden() && !g.Blind());
  g.End();
  IS(!g.Hidden());
  gl::refuse = true;
  gl::reads = 0;
  go();
  IS(g.Blind() && !g.Hidden() && gl::reads == 9);
  g.End();
  gl::refuse = false;
  gl::errors = 0;
  go();
  IS(g.Hidden() && !g.Blind());
  puts("Glance tests passed");
}
