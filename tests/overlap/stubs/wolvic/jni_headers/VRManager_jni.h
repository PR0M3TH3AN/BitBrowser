// Host stand-in: the memory the engine and the shell share.
#pragma once
#include <cstdint>
struct JNIEnv;
namespace content {
intptr_t Java_VRManager_getExternalContext(JNIEnv*);
void Java_VRManager_onMemoryDiffers(JNIEnv*, int32_t app_version, int32_t app_size, int32_t engine_version, int32_t engine_size);
}
