// Stand-in for tests/overlap only: a Quest 3, whatever is asked.
#pragma once
#include <cstring>
#define PROP_VALUE_MAX 92
inline int __system_property_get(const char*, char* v) { std::strcpy(v, "Quest 3"); return 7; }
