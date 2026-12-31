#pragma once
namespace base {
struct CommandLine {
  static CommandLine* ForCurrentProcess() {
    static CommandLine instance;
    return &instance;
  }
  const char* GetSwitchValueASCII(const char*) const { return "medium"; }
};
}
