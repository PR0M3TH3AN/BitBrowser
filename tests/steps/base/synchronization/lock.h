#pragma once
#include <mutex>
namespace base {
using Lock = std::mutex;
class AutoLock { public: explicit AutoLock(Lock& l) : g_(l) {} private: std::lock_guard<std::mutex> g_; };
}  // namespace base
