// Fake GL around ANGLE's actual TextureGL methods. The attachment check models
// one possible incompatibility, not an observation about a headset.
#include <atomic>
#include <sstream>
#include "driver.h"

namespace angle { enum class Result { Continue }; }
namespace gl {
constexpr int IMPLEMENTATION_MAX_NUM_LAYERS = 1, IMPLEMENTATION_MAX_FOCAL_POINTS = 2;
struct Context {};
struct FoveationState : State {
  GLuint bits = 0;
  GLuint getFoveatedFeatureBits() const { return bits; }
  bool operator==(const FoveationState& other) const {
    return bits == other.bits && points[0].gainX == other.points[0].gainX;
  }
};
}
struct TextureState {
  gl::FoveationState mFoveationState{};
  const auto& getFoveationState() const { return mFoveationState; }
};
using FunctionsGL = Driver;
struct StateManagerGL {
  void bindTexture(GLenum target, GLuint id) { CHECK(target == GL_TEXTURE_2D && id == 7); }
};
struct TextureGL {
  Driver driver;
  StateManagerGL manager;
  TextureState mState;
  gl::FoveationState mAppliedFoveation{};
  bool mFoveationRefused = false;
  GLuint mFoveationNotes = 0, mTextureID = 7;
  GLenum getType() const { return GL_TEXTURE_2D; }
  Driver* GetFunctionsGL(const gl::Context*) { return &driver; }
  StateManagerGL* GetStateManagerGL(const gl::Context*) { return &manager; }
  bool isFoveationRefused() const { return mFoveationRefused; }
  GLuint getFoveationNotes() const;
  angle::Result syncFoveation(const gl::Context*);
};
struct Texture {
  TextureGL* mTexture;
  TextureState& mState;
  GLuint getFoveatedFeatureBits() const;
};
using rx::FoveationAnswer;
using rx::kFoveationReadBackNotAnswered;
using rx::PassFoveationOn;
#define WARN() std::ostringstream()
#define ASSERT(x) ((void)0)
#define ToGLenum(x) (x)
#include "methods.h"

// BitBrowserFoveationHeld in the decoder unpacks ANGLE's private notes above bit 7.
int level(TextureGL& backend) {
  Texture texture{&backend, backend.mState};
  const auto bits = texture.getFoveatedFeatureBits();
  return gpu::BitBrowserFoveationHeldLevel(
      gpu::BitBrowserFoveationAnswer(bits & GL_FOVEATION_ENABLE_BIT_QCOM, bits >> 8), 5);
}

int main() {
  TextureGL backend;
  auto& wanted = backend.mState.mFoveationState;
  wanted.bits = GL_FOVEATION_ENABLE_BIT_QCOM;
  wanted.points = kWanted.points;
  // A pre-attachment read in the normal series can echo front-end state.
  CHECK(level(backend) == (PLAIN ? -1 : 5));
  backend.syncFoveation(nullptr);
  auto& driver = backend.driver;
  CHECK(driver.bits == (PLAIN ? 1 : 3));
  CHECK(driver.softens() && driver.density == .125f);
  CHECK(driver.held[0].focalX == -.5f && driver.held[1].focalX == .5f);
  CHECK(driver.held[0].gainX == 8 && driver.held[1].gainY == 4);
  CHECK(driver.held[2].gainX == 8 && driver.held[3].focalX == -.5f);
  CHECK(level(backend) == 5 && driver.errors.empty());
  const int calls = driver.asked;
  backend.syncFoveation(nullptr);
  CHECK(calls == driver.asked);
  // A fake driver accepts both requests, but fails the framebuffer only
  // when the caller selected scaled bins.
  gpu::BitBrowserFoveationProbe probe;
  CHECK(probe.Begin(5, true));
  if (driver.bits & GL_FOVEATION_SCALED_BIN_METHOD_BIT_QCOM)
    probe.Incomplete(5, true, false);
  CHECK(probe.Refused(5) == !PLAIN);
  // A real rejection still wins, including in the plain build.
  probe.Incomplete(5, true, false);
  CHECK(probe.Refused(5) && !probe.Refused(3));
  wanted.points[0].gainX = 10;
  CHECK(level(backend) == (PLAIN ? -1 : 5));
  backend.syncFoveation(nullptr);
  CHECK(driver.held[0].gainX == 10 && level(backend) == 5);
  for (int failure=0; failure<5; ++failure) {
    TextureGL bad;
    bad.mState.mFoveationState = wanted;
    auto& d = bad.driver;
    if (failure == 0) d.takesEnable = false;
    if (failure == 1) d.takesDensity = false;
    if (failure == 2) d.takesPoints = d.offered = 1;
    if (failure == 3) d.readBackErrs = true;
    if (failure == 4) d.readsBack = false;
    bad.syncFoveation(nullptr);
    CHECK(level(bad) == (failure < 3 ? 0 : -1));
    CHECK(d.errors.empty());
  }
  // With a missing extra point the enable bit alone would look successful.
  TextureGL partial;
  partial.mState.mFoveationState = wanted;
  partial.driver.takesPoints = 3;
  partial.syncFoveation(nullptr);
  CHECK(partial.getFoveationNotes() & rx::kFoveationFurtherPointsFailed);
  CHECK(level(partial) == (PLAIN ? 0 : 5));
  CHECK(!PLAIN || partial.driver.held[0].gainX == 0);
  // Ordinary off stays off. It cannot cause the trial to enable a texture.
  TextureGL untouched;
  untouched.syncFoveation(nullptr);
  CHECK(!untouched.driver.bits && untouched.driver.asked == 0);
  std::printf("%s: %d host checks passed\n", PLAIN ? "plain" : "normal", checks);
}
