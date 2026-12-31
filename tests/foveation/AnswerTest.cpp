// The question that tells a page whether softer edges came on (angle 0003, chromium 0069): the
// decoder's own bitbrowser_foveation.cc, against an ANGLE that turns down whatever the real one's
// ValidateGetTexParameterBase has no case for. test.sh reads those cases out of its source.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "gpu/command_buffer/common/bitbrowser_foveation.h"
#include "gpu/command_buffer/service/bitbrowser_foveation.h"
#include "ui/gl/gl_bindings.h"

#define CHECK(so) \
  do { if (!(so)) { std::printf("RED at line %d: %s\n", __LINE__, #so); std::exit(1); } ++checks; } while (0)
static int checks = 0;

static const std::set<std::string> kAllowed = {
#include "allowed.inc"
};

static int points_set = 0;
struct Spot { GLfloat x, y, gain_x, gain_y, area; };
static std::array<Spot, 2> spots;
static void SetPoint(GLuint name, GLuint layer, GLuint i, GLfloat x, GLfloat y,
                     GLfloat gain_x, GLfloat gain_y, GLfloat area) {
  CHECK(name == 7 && layer == 0 && i < spots.size());
  spots[i] = {x, y, gain_x, gain_y, area};
  ++points_set;
}
void* gl::GetGLProcAddress(const char*) { return reinterpret_cast<void*>(&SetPoint); }

struct Angle : gl::GLApi {
  bool turns_down_all = false;
  GLint bits = 0, notes = 0, offered = 2;
  GLfloat density = -1;
  std::vector<GLenum> errors;
  GLenum glGetErrorFn() override {
    if (errors.empty()) return GL_NO_ERROR;
    const GLenum e = errors.back();
    errors.pop_back();
    return e;
  }
  void glGetIntegervFn(GLenum, GLint* out) override { *out = 7; }
  void glGetTexParameterivFn(GLenum, GLenum what, GLint* out) override {
    const char* name = what == GL_TEXTURE_FOVEATED_FEATURE_BITS_QCOM ? "GL_TEXTURE_FOVEATED_FEATURE_BITS_QCOM"
        : what == GL_TEXTURE_FOVEATED_FEATURE_QUERY_QCOM ? "GL_TEXTURE_FOVEATED_FEATURE_QUERY_QCOM"
        : what == GL_TEXTURE_FOVEATED_NUM_FOCAL_POINTS_QUERY_QCOM ? "GL_TEXTURE_FOVEATED_NUM_FOCAL_POINTS_QUERY_QCOM" : "";
    CHECK(*name);
    if (turns_down_all || !kAllowed.count(name)) return errors.push_back(GL_INVALID_ENUM);
    *out = what == GL_TEXTURE_FOVEATED_FEATURE_BITS_QCOM ? (bits | notes << 8)
        : what == GL_TEXTURE_FOVEATED_FEATURE_QUERY_QCOM ? 1 : offered;
  }
  void glTexParameteriFn(GLenum, GLenum, GLint value) override { bits = value; }
  void glTexParameterfFn(GLenum, GLenum parameter, GLfloat value) override {
    CHECK(parameter == GL_TEXTURE_FOVEATED_MIN_PIXEL_DENSITY_QCOM);
    density = value;
  }
};

int main() {
  using namespace gpu;
  using namespace gpu::gles2;
  // Taken and confirmed: the page hears the strength it asked for.
  for (int level = 1; level <= 7; ++level) {
    Angle a;
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, level);
    CHECK(a.bits == 1);
    const int answer = BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D);
    CHECK(BitBrowserFoveationHeldLevel(answer, level) == level && answer >> 1 == 0 && a.errors.empty());
    // The driver took it without saying so.
    a.notes = 1 << 10;
    CHECK(BitBrowserFoveationHeldLevel(BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D), level) == -1);
    // It refused.
    a.bits = 0;
    a.notes = 1 << 5;
    CHECK(BitBrowserFoveationHeldLevel(BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D), level) == 0);
  }
  // Each centre belongs to its half in the shared texture. Acknowledgement
  // is independent of the requested gain, including when the driver is silent.
  constexpr BitBrowserFoveationSpots centres = {0.2f, -0.12f, -0.14f, 0.11f};
  for (int level : {5, 6, 7}) {
    Angle a;
    points_set = 0;
    const auto value = BitBrowserFoveationValue(level, centres);
    const auto q = BitBrowserFoveationSpotsOf(value);
    const float gain = level - 1;
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, value);
    CHECK(points_set == 2 && a.density == 0.125f);
    CHECK(spots[0].x == -0.5f + q[0] / 2 && spots[0].y == q[1]);
    CHECK(spots[1].x == 0.5f + q[2] / 2 && spots[1].y == q[3]);
    for (const auto& p : spots)
      CHECK(p.gain_x == 2 * gain && p.gain_y == gain && p.area == 0.25f);
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, 0);
    CHECK(points_set == 4);
    for (const auto& p : spots) CHECK(p.gain_x == 0 && p.gain_y == 0);
  }
  // No extension, insufficient focal points or the wrong target. A request
  // must never count as an acknowledgement.
  {
    Angle a;
    points_set = 0;
    ApplyBitBrowserFixedFoveation(&a, true, false, GL_TEXTURE_2D, 7);
    const int absent = BitBrowserFoveationHeld(&a, false, GL_TEXTURE_2D);
    CHECK(absent >> 1 == kBitBrowserFoveationNoExtension);
    CHECK(BitBrowserFoveationHeldLevel(absent, 7) == 0);
    a.offered = 1;
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, 6);
    CHECK(BitBrowserFoveationHeldLevel(BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D), 6) == 0);
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_CUBE_MAP, 7);
    CHECK(BitBrowserFoveationHeld(&a, true, GL_TEXTURE_CUBE_MAP) >> 1 == kBitBrowserFoveationNotSent);
    CHECK(a.bits == 0 && points_set == 0 && a.errors.empty());
  }
  // Off once it was on: every focal point is set again, and only then.
  {
    Angle a;
    points_set = 0;
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, 0);
    CHECK(points_set == 0);
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, 3);
    ApplyBitBrowserFixedFoveation(&a, true, true, GL_TEXTURE_2D, 0);
    CHECK(points_set == 4);
  }
  // Never sent.
  { Angle a; const int answer = BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D);
    CHECK(answer >> 1 == kBitBrowserFoveationNotSent && BitBrowserFoveationHeldLevel(answer, 3) == 0); }
  // A question turned down isn't an answer: nobody knows, and no error stays behind.
  { Angle a; a.bits = 1; a.turns_down_all = true; const int answer = BitBrowserFoveationHeld(&a, true, GL_TEXTURE_2D);
    CHECK(answer >> 1 == kBitBrowserFoveationNotAnswered && BitBrowserFoveationHeldLevel(answer, 3) == -1 && a.errors.empty()); }
  std::printf("Foveation answer tests passed (%d checks)\n", checks);
}
