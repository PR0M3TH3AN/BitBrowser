// Host stand-in: what is logged goes nowhere.
// SPDX-License-Identifier: MIT
#pragma once
#include <sstream>
#define LOG(level) std::ostringstream()
