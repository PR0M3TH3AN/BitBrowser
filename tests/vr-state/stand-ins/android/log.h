// SPDX-License-Identifier: MIT
#pragma once
enum { ANDROID_LOG_INFO = 4, ANDROID_LOG_DEBUG, ANDROID_LOG_WARN, ANDROID_LOG_ERROR, ANDROID_LOG_VERBOSE };
inline int __android_log_print(int, const char*, const char*, ...) { return 0; }
