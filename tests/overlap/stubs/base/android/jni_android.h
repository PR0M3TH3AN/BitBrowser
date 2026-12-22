// Host stand-in.
#pragma once
struct JNIEnv;
namespace base::android {
inline JNIEnv* AttachCurrentThread() { return nullptr; }
}  // namespace base::android
#define DCHECK(x) ((void)(x))
