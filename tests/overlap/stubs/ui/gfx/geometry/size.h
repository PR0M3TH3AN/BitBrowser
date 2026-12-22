// Host stand-in.
#pragma once
namespace gfx {
class Size {
 public:
  Size(int width, int height) : width_(width), height_(height) {}
  int width() const { return width_; }
  int height() const { return height_; }

 private:
  int width_, height_;
};
}  // namespace gfx
