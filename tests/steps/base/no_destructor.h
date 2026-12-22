#pragma once
namespace base {
template <typename T> class NoDestructor {
 public:
  T& operator*() { return value_; }
 private:
  T value_{};
};
}  // namespace base
