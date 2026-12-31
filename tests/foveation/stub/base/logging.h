// A stand-in for Chromium's, for AnswerTest.cpp only.
#pragma once
#include <iostream>
struct NoLog { template <typename T> NoLog& operator<<(const T&) { return *this; } };
#define LOG(level) NoLog()
