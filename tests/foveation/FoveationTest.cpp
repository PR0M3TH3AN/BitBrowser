// What we make of a driver's answers to softer edges (angle 0002, chromium 0064): ANGLE's own
// FoveationGL.h against made-up drivers, and the numbers that carry the answer to a page.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "gpu/command_buffer/common/bitbrowser_foveation.h"
#include "libANGLE/renderer/gl/FoveationGL.h"

#define CHECK(so) \
  do { if (!(so)) { std::printf("RED at line %d: %s\n", __LINE__, #so); std::exit(1); } ++checks; } while (0)
static int checks = 0;

struct Point { float focalX, focalY, gainX, gainY, foveaArea; };
struct State {
  std::array<Point, 2> points;
  float getMinPixelDensity() const { return 0.125f; }
  const Point& getFocalPoint(uint32_t, uint32_t i) const { return points.at(i); }
};

struct Driver {
  // How it behaves.
  GLint features = 3, offered = 4;
  bool pointsOnlyOnceEnabled = false, readsBack = true, readBackErrs = false, featuresErr = false,
       pointsErr = false, takesScaledBins = true, takesEnable = true, takesDensity = true, lost = false;
  int takesPoints = 4;
  // What it holds.
  mutable GLint bits = 0;
  mutable float density = 0;
  mutable std::array<Point, 16> held = {};
  mutable std::vector<GLenum> errors;
  mutable int asked = 0;

  GLenum getError() const {
    ++asked;
    if (lost) return 0x0507;
    if (errors.empty()) return GL_NO_ERROR;
    const GLenum e = errors.front();
    errors.erase(errors.begin());
    return e;
  }
  void getTexParameteriv(GLenum, GLenum what, GLint* out) const {
    if (what == GL_TEXTURE_FOVEATED_FEATURE_QUERY_QCOM) {
      if (featuresErr) errors.push_back(GL_INVALID_ENUM); else *out = features;
    } else if (what == GL_TEXTURE_FOVEATED_NUM_FOCAL_POINTS_QUERY_QCOM) {
      if (pointsErr) errors.push_back(GL_INVALID_ENUM);
      else *out = pointsOnlyOnceEnabled && !(bits & 1) ? 0 : offered;
    } else {
      CHECK(what == GL_TEXTURE_FOVEATED_FEATURE_BITS_QCOM);
      if (readBackErrs) errors.push_back(GL_INVALID_ENUM); else *out = readsBack ? bits : 0;
    }
  }
  void texParameteri(GLenum, GLenum what, GLint value) const {
    CHECK(what == GL_TEXTURE_FOVEATED_FEATURE_BITS_QCOM);
    if (!takesEnable || (!takesScaledBins && (value & 2))) errors.push_back(GL_INVALID_OPERATION);
    else bits = value;
  }
  void texParameterf(GLenum, GLenum what, GLfloat value) const {
    CHECK(what == GL_TEXTURE_FOVEATED_MIN_PIXEL_DENSITY_QCOM);
    if (takesDensity) density = value; else errors.push_back(GL_INVALID_OPERATION);
  }
  void textureFoveationParametersQCOM(GLuint, GLuint layer, GLuint i, GLfloat x, GLfloat y, GLfloat gx,
                                      GLfloat gy, GLfloat area) const {
    CHECK(layer == 0);
    if (!(bits & 1)) errors.push_back(GL_INVALID_OPERATION);
    else if (static_cast<int>(i) >= takesPoints) errors.push_back(GL_INVALID_VALUE);
    else held.at(i) = {x, y, gx, gy, area};
  }
  // Softer at the edge only if no point of the driver's asks for full detail everywhere.
  bool softens() const {
    if (!(bits & 1)) return false;
    for (int i = 0; i < takesPoints; ++i) if (held.at(i).gainX == 0) return false;
    return true;
  }
};

static const State kWanted = {{{{-0.5f, 0, 8, 4, 0.25f}, {0.5f, 0, 8, 4, 0.25f}}}};
static rx::FoveationAnswer Pass(const Driver& d, bool enabled = false, const State& s = kWanted) {
  const rx::FoveationAnswer a = rx::PassFoveationOn(&d, GL_TEXTURE_2D, 7, s, 2, enabled);
  CHECK(d.errors.empty());
  CHECK(a.notes < 1u << rx::kFoveationNoteBits);
  CHECK(a.refused != d.softens() || (a.notes & rx::kFoveationFurtherPointsFailed));
  return a;
}

int main() {
  using namespace rx;
  { Driver d; d.errors = {GL_INVALID_VALUE, GL_INVALID_ENUM};  // somebody else's
    const auto a = Pass(d); CHECK(!a.refused && a.notes == 0 && d.bits == 3 && d.density == 0.125f);
    CHECK(d.held[0].focalX == -0.5f && d.held[1].focalX == 0.5f && d.held[2].focalX == -0.5f && d.held[3].gainX == 8);
    CHECK(d.asked < 16); }
  // A point the application left alone repeats the one it set.
  { Driver d; const State one = {{{{0, 0, 0, 0, 0}, {0.5f, 0, 8, 4, 0.25f}}}};
    CHECK(!Pass(d, false, one).refused && d.held[0].focalX == 0.5f && d.held[3].focalX == 0.5f); }
  // The odd answers that angle 0001 took for a refusal, and undid.
  { Driver d; d.readBackErrs = true; const auto a = Pass(d);
    CHECK(!a.refused && a.notes == (kFoveationReadBackNotAnswered | 1u << kFoveationErrorShift)); }
  { Driver d; d.readsBack = false; const auto a = Pass(d);
    CHECK(!a.refused && a.notes == kFoveationReadBackNotEnabled); }
  { Driver d; d.pointsOnlyOnceEnabled = true; const auto a = Pass(d); CHECK(!a.refused && a.notes == 0); }
  { Driver d; d.pointsErr = true; d.takesPoints = 2; const auto a = Pass(d);
    CHECK(!a.refused && a.notes == (kFoveationPointsNotAnswered | 1u << kFoveationErrorShift)); }
  { Driver d; d.featuresErr = true; const auto a = Pass(d); CHECK(!a.refused && d.bits == 3); }
  { Driver d; d.features = 0; const auto a = Pass(d);
    CHECK(!a.refused && a.notes == kFoveationFeaturesNotOffered); }
  { Driver d; d.features = 1; const auto a = Pass(d); CHECK(!a.refused && d.bits == 1 && a.notes == kFoveationScaledBinsNotOffered); }
  { Driver d; d.takesScaledBins = false; const auto a = Pass(d);
    CHECK(!a.refused && d.bits == 1 && (a.notes & kFoveationEnableFailed)); }
  // Real refusals: full detail everywhere, no error left, and which step it was.
  { Driver d; d.takesEnable = false; const auto a = Pass(d);
    CHECK(a.refused && a.notes == (kFoveationEnableFailed | 3u << kFoveationErrorShift)); }
  { Driver d; d.takesDensity = false; const auto a = Pass(d);
    CHECK(a.refused && a.notes == (kFoveationDensityFailed | 3u << kFoveationErrorShift)); CHECK(d.held[0].gainX == 0); }
  { Driver d; d.offered = d.takesPoints = 1; const auto a = Pass(d);
    CHECK(a.refused && a.notes == (kFoveationTooFewPoints | kFoveationPointsFailed | 2u << kFoveationErrorShift));
    CHECK(d.held[0].gainX == 0); }
  // One of the driver's own further points can't be set: said, for then nothing is saved.
  { Driver d; d.offered = 4; d.takesPoints = 3; const auto a = Pass(d);
    CHECK(!a.refused && a.notes == (kFoveationFurtherPointsFailed | 2u << kFoveationErrorShift)); }
  { Driver d; d.lost = true; const auto a = Pass(d); CHECK(a.refused && a.notes >> kFoveationErrorShift == 4 && d.asked < 200); }
  // Off again: gain 0 on a texture that has it. And nonsense for the number of points.
  { Driver d; Pass(d); const State off = {{{{-0.5f, 0, 0, 0, 0}, {0.5f, 0, 0, 0, 0}}}};
    const auto a = PassFoveationOn(&d, GL_TEXTURE_2D, 7, off, 2, true); CHECK(!a.refused && a.notes == 0 && !d.softens()); }
  { Driver d; d.offered = 1 << 30; d.takesPoints = 16; CHECK(!Pass(d).refused); }

  // The number on its way there: each strength and both eyes' places.
  using namespace gpu;
  static_assert(kBitBrowserFoveationNoteBits == kFoveationNoteBits);
  static_assert(kBitBrowserFoveationUnconfirmed == (kFoveationReadBackNotAnswered | kFoveationReadBackNotEnabled));
  const BitBrowserFoveationSpots spots = {0.2f, -0.1f, -0.99f, 0.99f};
  for (int level = 0; level <= 7; ++level) {
    const int v = BitBrowserFoveationValue(level, spots);
    CHECK(v >= 0 && BitBrowserFoveationLevelOf(v) == level && BitBrowserFoveationLevelOf(level) == level);
    const auto back = BitBrowserFoveationSpotsOf(v);
    for (int i = 0; i < 4; ++i) CHECK(back[i] - spots[i] < 0.01f && spots[i] - back[i] < 0.01f);
    CHECK(BitBrowserFoveationSpotsOf(level)[2] == 0);
  }
  CHECK(BitBrowserFoveationLevelOf(BitBrowserFoveationValue(9, spots)) == 7);
  CHECK(BitBrowserFoveationLevelOf(BitBrowserFoveationValue(-3, spots)) == 0);
  CHECK(BitBrowserFoveationLevelOf(7) == 7);
  // Even the largest four legal offsets and strongest level fit signed GLint.
  const auto limit = BitBrowserFoveationValue(7, {0.999f, 0.999f, 0.999f, 0.999f});
  CHECK(limit == 0x7fffffff);
  for (float v : BitBrowserFoveationSpotsOf(BitBrowserFoveationValue(7, {1, -1, 2, -3})))
    CHECK(v == 0);
  constexpr auto empty = BitBrowserUnknownFoveationAnswers();
  static_assert(empty.size() == 8);
  for (const int answer : empty) CHECK(answer == -1);
  // And back.
  const int all = BitBrowserFoveationAnswer(true, 0xFFFF);
  CHECK(all > 0 && (all & 1) && all >> 1 == 0xFFFF && BitBrowserFoveationAnswer(false, 0) == 0);
  std::printf("Foveation tests passed (%d checks)\n", checks);
}
