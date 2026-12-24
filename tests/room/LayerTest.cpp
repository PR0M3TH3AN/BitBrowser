// A flat layer at its usual size is handed to the headset exactly as before Room layout (wolvic
// 0148): the same bits in pose and size. One that is scaled gets the scale in its size,
// but only once Room layout was on (wolvic 0160): until then no line of it runs.
#include <cstdio>
#include <cstring>
#include "OpenXRLayers.h"
#include "RoomLayout.h"
#include "vrb/Matrix.h"
#include "vrb/Vector.h"

using namespace crow;

namespace {
struct Quad : OpenXRLayerQuad {
  explicit Quad(const VRLayerQuadPtr& aLayer) {
    layer = aLayer;
    swapchain = OpenXRSwapChain::create();
  }
  const XrCompositionLayerQuad& Shown(uint32_t aEye) const { return xrLayers[aEye]; }
};

struct Curve : OpenXRLayerCylinder {
  explicit Curve(const VRLayerCylinderPtr& aLayer) {
    layer = aLayer;
    swapchain = OpenXRSwapChain::create();
  }
  const XrCompositionLayerCylinderKHR& Shown(uint32_t aEye) const { return xrLayers[aEye]; }
};

int failed = 0;
void Check(bool aOk, const char* aWhat) {
  if (!aOk) { printf("FAIL %s\n", aWhat); ++failed; }
}
bool Near(float a, float b) { return fabsf(a - b) < 0.0005f; }

vrb::Matrix At(float aYaw, float aPitch) {
  return vrb::Matrix::Translation(vrb::Vector(0.4f, -0.2f, -4.2f))
      .PostMultiply(vrb::Matrix::Rotation(vrb::Vector(0.0f, 1.0f, 0.0f), aYaw))
      .PostMultiply(vrb::Matrix::Rotation(vrb::Vector(1.0f, 0.0f, 0.0f), aPitch));
}
}  // namespace

int main() {
  const VRLayerQuadPtr layer = VRLayerQuad::Create(1280, 720, VRLayerSurface::SurfaceType::FBO);
  layer->SetWorldSize(4.0f, 2.25f);
  Quad quad(layer);
  const XrPosef none{{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}};
  int same = 0, scaled = 0;
  for (int yaw = -180; yaw <= 180; yaw += 5) {
    for (int pitch = -60; pitch <= 60; pitch += 5) {
      const vrb::Matrix usual = At(yaw * 0.0174533f, pitch * 0.0174533f);
      layer->SetModelTransform(device::Eye::Left, usual);
      layer->SetModelTransform(device::Eye::Right, usual);
      quad.Update(XR_NULL_HANDLE, none, XR_NULL_HANDLE);
      const XrPosef before = MatrixToXrPose(usual);
      XrCompositionLayerQuad shown = quad.Shown(0);
      Check(!memcmp(&shown.pose, &before, sizeof(before)), "a layer at its usual size has another pose");
      Check(shown.size.width == 4.0f && shown.size.height == 2.25f, "a layer at its usual size has another size");
      ++same;
      for (float scale: {0.165f, 0.6f, 1.5f}) {
        const vrb::Matrix model = usual.PostMultiply(vrb::Matrix::Identity().Scale(vrb::Vector(scale, scale, scale)));
        layer->SetModelTransform(device::Eye::Left, model);
        layer->SetModelTransform(device::Eye::Right, model);
        room::gUsed = false;
        quad.Update(XR_NULL_HANDLE, none, XR_NULL_HANDLE);
        shown = quad.Shown(0);
        const XrPosef old = MatrixToXrPose(model);
        Check(!memcmp(&shown.pose, &old, sizeof(old)) && shown.size.width == 4.0f && shown.size.height == 2.25f,
              "Room layout never on, and yet its code ran");
        room::gUsed = true;
        quad.Update(XR_NULL_HANDLE, none, XR_NULL_HANDLE);
        shown = quad.Shown(0);
        const XrQuaternionf &a = shown.pose.orientation, &b = before.orientation;
        Check(Near(fabsf(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w), 1.0f), "a scaled layer is turned");
        Check(!memcmp(&shown.pose.position, &before.position, sizeof(before.position)), "a scaled layer has moved");
        Check(Near(shown.size.width, 4.0f * scale) && Near(shown.size.height, 2.25f * scale), "a scaled layer has another size");
        ++scaled;
      }
      if (failed > 5) return 1;
    }
  }
  // A curved one (wolvic 0165): its radius grows with everything else, and is untouched until then.
  const VRLayerCylinderPtr bent = VRLayerCylinder::Create(800, 450, VRLayerSurface::SurfaceType::AndroidSurface);
  bent->SetRadius(3.72f);
  Curve curve(bent);
  for (float size: {1.0f, 0.3f, 1.4f}) {
    const float radius = 3.72f * size;
    const vrb::Matrix model = At(0.4f, 0.0f).PostMultiply(vrb::Matrix::Identity().Scale(vrb::Vector(radius, 1.3f * size, radius)));
    bent->SetModelTransform(device::Eye::Left, model);
    bent->SetModelTransform(device::Eye::Right, model);
    for (bool used: {false, true}) {
      room::gUsed = used;
      curve.Update(XR_NULL_HANDLE, none, XR_NULL_HANDLE);
      const XrCompositionLayerCylinderKHR& seen = curve.Shown(0);
      Check(used && size != 1.0f ? Near(seen.radius, radius) : seen.radius == 3.72f, "a curved layer has another radius");
      Check(Near(seen.pose.position.x, 0.4f) && Near(seen.pose.position.z, -4.2f), "a curved layer has moved");
    }
  }
  if (!failed) printf("ok   %d flat layers at their usual size as before to the bit, %d scaled ones in size only\n", same, scaled);
  return failed ? 1 : 0;
}
