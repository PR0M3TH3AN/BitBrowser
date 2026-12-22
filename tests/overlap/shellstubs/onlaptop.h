// Stand-in for tests/overlap only: what the NDK's own library allows and the laptop's doesn't.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace std {
template <typename T>
class vector<const T, allocator<const T>> : public vector<T> {
 public:
  using vector<T>::vector;
};
}  // namespace std
