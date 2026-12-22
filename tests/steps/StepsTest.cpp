#include "wolvic/browser/vr/wvr_frame_steps.h"
#include <cstdio>
#include <cstdlib>

// The frame hand-off's step times (chromium 0048), without Chromium: its own
// file, over small stand-ins for the parts of base it uses.
#define CHECK_THAT(x) \
  do { if (!(x)) { std::printf("line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

using wolvic::WvrFrameSteps;
using Mark = WvrFrameSteps::Mark;

base::TimeTicks At(int us) {
  return base::TimeTicks() + base::Seconds(1) + base::Microseconds(us);
}

// One frame from `at`: `page` of page work, 1 ms of commands, 0.5 of copy, 0.3
// until the page asks for its next, 6 of waiting.
void Frame(int at, int page = 4000) {
  WvrFrameSteps::PassedAt(Mark::kGiven, At(at));
  at += page;
  WvrFrameSteps::PassedAt(Mark::kSubmitted, At(at));
  WvrFrameSteps::PassedAt(Mark::kSignaled, At(at + 1000));
  WvrFrameSteps::PassedAt(Mark::kCopied, At(at + 1500));
  WvrFrameSteps::PassedAt(Mark::kOffered, At(at + 1800));
  WvrFrameSteps::PassedAt(Mark::kTaken, At(at + 7800));
}

void SaysEachStep() {
  WvrFrameSteps::Start();
  // One in ten is slow in the page: it moves the 95th, not the middle.
  int at = 0;
  for (int i = 0; i <= 100; ++i) {
    Frame(at, i % 10 == 9 ? 9000 : 4000);
    at += i % 10 == 9 ? 18900 : 13900;
  }
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got == "{\"frames\":100,\"frameMs\":[1390,1890],\"pageMs\":[400,900],"
                    "\"commandsMs\":[100,100],\"copyMs\":[50,50],\"askMs\":[30,30],\"waitMs\":[600,600]}");
}

void SaysNothingFromTooFewOrOnceStopped() {
  WvrFrameSteps::Start();
  for (int i = 0; i < 20; ++i) Frame(i * 13900);
  CHECK_THAT(!WvrFrameSteps::Stop());
  for (int i = 0; i < 50; ++i) Frame(i * 13900);
  CHECK_THAT(!WvrFrameSteps::Stop());
}

void LeavesOutFramesThePageDidNotDraw() {
  WvrFrameSteps::Start();
  WvrFrameSteps::PassedAt(Mark::kCopied, At(0));  // Begun before the test did.
  for (int i = 1; i <= 60; ++i) {
    if (i % 2) {
      Frame(i * 13900);
    } else {
      WvrFrameSteps::PassedAt(Mark::kGiven, At(i * 13900));
      WvrFrameSteps::PassedAt(Mark::kOffered, At(i * 13900 + 9000));
      WvrFrameSteps::PassedAt(Mark::kTaken, At(i * 13900 + 9100));
    }
  }
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got && got->starts_with("{\"frames\":30,"));
}

// load("step") is a Stop and a Start: a part too short to say anything still ends there.
void APartTooShortStillEnds() {
  WvrFrameSteps::Start();
  for (int i = 0; i < 5; ++i) Frame(i * 13900, 9000);
  CHECK_THAT(!WvrFrameSteps::Stop());
  WvrFrameSteps::Start();
  for (int i = 5; i <= 35; ++i) Frame(i * 13900);
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got && got->starts_with("{\"frames\":30,") &&
             got->find("\"pageMs\":[400,400]") != std::string::npos);
}

int main() {
  APartTooShortStillEnds();
  SaysEachStep();
  SaysNothingFromTooFewOrOnceStopped();
  LeavesOutFramesThePageDidNotDraw();
  std::puts("step times: 4 checks pass");
}
