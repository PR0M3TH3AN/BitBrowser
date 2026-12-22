#pragma once
#include <sstream>
#include <string>
namespace base { template <typename N> std::string NumberToString(N n) { std::ostringstream s; s << n; return s.str(); } }
