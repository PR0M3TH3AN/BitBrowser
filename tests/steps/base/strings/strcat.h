#pragma once
#include <initializer_list>
#include <string>
#include <string_view>
namespace base {
inline void StrAppend(std::string* to, std::initializer_list<std::string_view> all) { for (auto s : all) to->append(s); }
inline std::string StrCat(std::initializer_list<std::string_view> all) { std::string s; StrAppend(&s, all); return s; }
}  // namespace base
