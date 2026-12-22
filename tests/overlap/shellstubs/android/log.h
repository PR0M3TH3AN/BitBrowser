// Stand-in for tests/overlap only.
#pragma once
enum { ANDROID_LOG_VERBOSE = 2, ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR };
inline int __android_log_print(int, const char*, const char*, ...) { return 0; }
inline void __android_log_assert(const char*, const char*, const char*, ...) { __builtin_abort(); }
