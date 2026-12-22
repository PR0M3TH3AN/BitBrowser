// Stand-in for Chromium's own, for tests/steps only: keeps the last line.
#pragma once
#include <sstream>
#include <string>
inline std::string g_logged;
struct Logged { std::ostringstream s; ~Logged() { g_logged = s.str(); } };
#define LOG(level) Logged().s
