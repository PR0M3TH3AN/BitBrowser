// What stands well before the windows is placed from the eyes (wolvic 0167): the same sum as
// BrowserWorld::State::ApartTransform, with the app's matrices. The scene's root is on top of it.
#include <cstdio>
#include "RoomLayout.h"
#include "vrb/Matrix.h"
#include "vrb/Vector.h"

using namespace crow;
using vrb::Matrix;
using vrb::Vector;

namespace {
int failed = 0;
void Check(bool aOk, const char* aWhat) { if (!aOk) { printf("FAIL %s\n", aWhat); ++failed; } }
Matrix Sized(float s) { return Matrix::Identity().Scale(Vector(s, s, s)); }
Matrix Root(const room::Together& t) {
  const room::V3 o = t.at({});
  return Matrix::Translation(Vector(o.x, o.y, o.z)).PostMultiply(Sized(t.size()));
}
Matrix Apart(const room::Together& t, const Matrix& hangs, float right, float down) {
  const Vector eyes(0.0f, room::kEyes, 0.0f);
  return Root(t).AfineInverse().PostMultiply(Matrix::Translation(eyes))
      .PostMultiply(Matrix::Rotation(Vector(0.0f, 1.0f, 0.0f), -right))
      .PostMultiply(Matrix::Rotation(Vector(1.0f, 0.0f, 0.0f), -down))
      .PostMultiply(Sized(t.apart())).PostMultiply(Matrix::Translation(-eyes)).PostMultiply(hangs);
}
}

int main() {
  const Matrix menu = Matrix::Translation(Vector(0.0f, 1.6f, -2.0f)), keys = Matrix::Translation(Vector(-0.15f, 0.1f, -2.5f));
  for (const auto& to: {std::pair<float, float>{3.8f, 2.8f}, {0.0f, 1.5f}, {3.8f, 1.0f}, {-3.0f, 0.3f}, {0.0f, 0.2f}}) {
    room::Together t;
    t.set(to.first, to.second);
    for (const Matrix& each: {menu, keys}) {
      const Matrix shown = Root(t).PostMultiply(Apart(t, each, 0.0f, 0.0f));
      const Vector a = shown.MultiplyPosition(Vector(-0.5f, 0.0f, 0.0f)), b = shown.MultiplyPosition(Vector(0.5f, 0.0f, 0.0f));
      const Vector eyes(0.0f, room::kEyes, 0.0f), mid = shown.GetTranslation() - eyes, usual = each.GetTranslation() - eyes;
      Check(fabsf((b - a).Magnitude() / mid.Magnitude() * usual.Magnitude() - 1.0f) < 0.002f, "as large to the eye as ever");
      Check((mid.Normalize() - usual.Normalize()).Magnitude() < 0.002f, "and in the same place");
    }
    const Vector right = Root(t).PostMultiply(Apart(t, menu, 0.7f, 0.0f)).GetTranslation();
    Check(right.x() > 0.0f && fabsf(atan2f(right.x(), -right.z()) - 0.7f) < 0.002f, "to the right with its window");
    const Vector low = Root(t).PostMultiply(Apart(t, menu, 0.0f, 0.1f)).GetTranslation();
    Check(fabsf(atan2f(room::kEyes - low.y(), -low.z()) - 0.1f) < 0.002f, "lower, not higher");
  }
  if (!failed) puts("ok   keyboard and menu keep their size and place to the eye");
  return failed ? 1 : 0;
}
