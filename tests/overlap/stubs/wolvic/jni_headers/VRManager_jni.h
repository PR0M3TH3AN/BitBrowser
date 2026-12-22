// Host stand-in: the memory the engine and the shell share.
#pragma once
#include <cstdint>
struct JNIEnv;
namespace content {
intptr_t Java_VRManager_getExternalContext(JNIEnv*);
}
