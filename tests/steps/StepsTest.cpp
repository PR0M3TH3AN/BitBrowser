#include "wolvic/browser/vr/wvr_frame_steps.h"
#include "base/logging.h"
#include <algorithm>
#include <vector>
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
                    "\"commandsMs\":[100,100],\"copyMs\":[50,50],\"askMs\":[30,30],\"waitMs\":[600,600],\"wakesMs\":null,\"paceMs\":null}");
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

// Overlapped: a frame every 15 ms, each under way for 23, so the next one's page works meanwhile.
// The page waits 2 ms for the last copy, which isn't its own work. Every fifth frame isn't drawn.
void TimesOverlappedFramesByTheirNumber() {
  WvrFrameSteps::Start();
  struct Event { int at; Mark mark; uint64_t number; int waited; };
  std::vector<Event> events;
  for (int i = 1; i <= 100; ++i) {
    const int at = i * 15000;
    const uint64_t n = i;
    events.push_back({at, Mark::kGiven, n, 0});
    if (i % 5 == 0) continue;
    events.push_back({at + 14000, Mark::kSubmitted, n, 2000});
    events.push_back({at + 16000, Mark::kSignaled, n, 0});
    events.push_back({at + 17000, Mark::kCopied, n, 0});
    events.push_back({at + 17001, Mark::kOffered, n, 0});
    events.push_back({at + 23001, Mark::kTaken, n, 0});
  }
  std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
  for (const Event& e : events) {
    WvrFrameSteps::OverlappedPassedAt(e.mark, e.number, At(e.at), base::Microseconds(e.waited));
  }
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got == "{\"frames\":80,\"frameMs\":[1500,1500],\"pageMs\":[1200,1200],"
                    "\"commandsMs\":[200,200],\"copyMs\":[100,100],\"askMs\":[0,0],\"waitMs\":[600,600],\"wakesMs\":null,\"paceMs\":null}");
}

// The shell's stamps for the frame that Frame(at) offered at `at` + 5800 and saw taken 6000 later.
void Stamps(int at, int woke, int asked, int paced, int sent) {
  auto ns = [at](int us) { return us ? (1000000LL + at + 5800 + us) * 1000 : 0; };
  WvrFrameSteps::ShellStamps(ns(woke), ns(asked), ns(paced), ns(sent));
}

void SaysHowLongEachSideTookToWake() {
  WvrFrameSteps::Start();
  // Two in three the shell was waiting for: it woke 0.7 ms late. The engine always wakes 0.5 late.
  for (int i = 0; i <= 90; ++i) {
    Frame(i * 13900);
    Stamps(i * 13900, i % 3 ? 700 : 0, 1000, 5000, 5500);
  }
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got && got->ends_with(",\"wakesMs\":[120,120],\"paceMs\":[400,400]}"));
  CHECK_THAT(g_logged == "BitBrowser wakes, ms (middle/95th): 91 frames, the shell waiting for 60; "
                         "shell wakes 0.7/0.7; until the headset's wait 0.3/1; headset's wait 4/4; position sent 0.5/0.5; "
                         "engine wakes 0.5/0.5; both wakes 1.2/1.2");
}

// Another frame's stamps, none at all, or a test the shell doesn't know of: nothing is said.
void LeavesOutStampsThatDoNotFit() {
  g_logged.clear();
  WvrFrameSteps::Start();
  for (int i = 0; i < 100; ++i) {
    Frame(i * 13900);
    switch (i % 6) {
      case 0: Stamps(i * 13900, -300, 1000, 5000, 5500); break;   // Woke before the offer.
      case 1: Stamps(i * 13900, 700, 600, 5000, 5500); break;     // The headset was asked before that.
      case 2: Stamps(i * 13900, 700, 1000, 5000, 4900); break;    // Sent before that.
      case 3: Stamps(i * 13900, 700, 1000, 5000, 6100); break;    // Sent after it was taken.
      case 4: WvrFrameSteps::ShellStamps(0, 0, 0, 0); break;
      case 5: Stamps(i * 13900, 700, 1000, 900, 5500); break;  // Let go before it was asked.
    }
  }
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got && got->ends_with(",\"wakesMs\":null,\"paceMs\":null}"));
  CHECK_THAT(g_logged.empty());
  for (int i = 0; i < 50; ++i) Stamps(i * 13900, 700, 1000, 5000, 5500);  // No test running.
  CHECK_THAT(!WvrFrameSteps::Stop() && g_logged.empty());
}

// Part of the test one way, part the other: the wakes of the first don't speak for both.
void SaysNoWakesWithOverlappedFramesInThePart() {
  WvrFrameSteps::Start();
  for (int i = 0; i <= 40; ++i) {
    Frame(i * 13900);
    Stamps(i * 13900, 700, 1000, 5000, 5500);
  }
  WvrFrameSteps::OverlappedPassedAt(Mark::kGiven, 1, At(41 * 13900));
  const auto got = WvrFrameSteps::Stop();
  CHECK_THAT(got && got->ends_with(",\"wakesMs\":null,\"paceMs\":null}"));
  // The next part starts afresh.
  WvrFrameSteps::Start();
  for (int i = 0; i <= 40; ++i) {
    Frame(i * 13900);
    Stamps(i * 13900, 700, 1000, 5000, 5500);
  }
  const auto next = WvrFrameSteps::Stop();
  CHECK_THAT(next && next->ends_with(",\"wakesMs\":[120,120],\"paceMs\":[400,400]}"));
}

std::string Stretch(double hz, int now) {
  return WvrFrameSteps::StopStretch(hz, At(now)).value_or("nothing");
}
bool Has(const std::string& all, const char* part) { return all.find(part) != std::string::npos; }

// 72 a second. On time, but for one frame in ten the page made two refreshes long, one in twenty
// the copy did, and one that took a second. Late ones sit out the headset's pacing too: not to blame.
void AStretchSaysWhichStepMadeFramesLate() {
  WvrFrameSteps::StartStretch();
  int at = 0;
  for (int i = 0; i <= 100; ++i) {
    const bool page = i % 10 == 9, stop = i == 50;
    Frame(at, page ? 9000 : 4000);
    // The pacing takes most of the wait: 5.5 of the 6 ms.
    const int offered = at + (page ? 5000 : 0);
    Stamps(offered, 100, 200, 5700, 5800);
    at += stop ? 1000000 : page ? 27800 : 13900;
  }
  const std::string got = Stretch(72, at);
  CHECK_THAT(got.starts_with("\"frames\":100,\"frameMs\":[1390,2780],\"pageMs\":[400,900],"));
  CHECK_THAT(Has(got, "\"paceMs\":[550,550]"));
  CHECK_THAT(Has(got, ",\"refreshes\":[89,10,0,1],\"slowest\":[11,0,0,0,0],\"worst\":1000"));
}

// Without the pacing taken out, the wait would be the longest of every late frame here.
void AStretchBlamesTheWaitOnlyForItsOwnPart() {
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 60; ++i) {
    Frame(i * 27800);
    // Half of them: no pacing to speak of, so the wait is its own.
    i % 2 ? Stamps(i * 27800, 100, 200, 300, 5900) : Stamps(i * 27800, 100, 200, 5700, 5800);
  }
  CHECK_THAT(Has(Stretch(72, 61 * 27800), "\"refreshes\":[0,60,0,0],\"slowest\":[30,0,0,0,30],"));
}

void AStretchCountsLateFramesOnlyWhenItKnowsTheRateAndThePacing() {
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 30; ++i) Frame(i * 27800);
  CHECK_THAT(Has(Stretch(72, 31 * 27800), "\"refreshes\":[0,30,0,0],\"slowest\":[0,0,0,0,0],"));
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 30; ++i) Frame(i * 27800);
  CHECK_THAT(Has(Stretch(0, 31 * 27800), "\"refreshes\":null,\"slowest\":null,"));
  WvrFrameSteps::StartStretch();
  for (int i = 0; i < 20; ++i) Frame(i * 13900);
  CHECK_THAT(Stretch(72, 0) == "nothing");
}

// The longest time without a frame: past what a kept time can hold, in frames the page didn't draw,
// and in one that never ends.
void AStretchSaysTheLongestStop() {
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 30; ++i) Frame(i * 13900 + (i > 20 ? 3000000 : 0));
  CHECK_THAT(Has(Stretch(72, 31 * 13900 + 3000000), "\"worst\":3013"));
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 30; ++i) Frame(i * 13900);
  WvrFrameSteps::PassedAt(Mark::kGiven, At(31 * 13900));  // Not drawn.
  WvrFrameSteps::PassedAt(Mark::kGiven, At(31 * 13900 + 2000000));
  CHECK_THAT(Has(Stretch(72, 31 * 13900 + 2010000), "\"worst\":2000"));
  WvrFrameSteps::StartStretch();
  for (int i = 0; i <= 30; ++i) Frame(i * 13900);
  CHECK_THAT(Has(Stretch(72, 30 * 13900 + 90000000), "\"worst\":60000"));
}

void AStretchOfOverlappedFramesBlamesNoStep() {
  WvrFrameSteps::StartStretch();
  for (int i = 1; i <= 40; ++i) {
    const int at = i * 27800;
    WvrFrameSteps::OverlappedPassedAt(Mark::kGiven, i, At(at));
    WvrFrameSteps::OverlappedPassedAt(Mark::kSubmitted, i, At(at + 9000));
    WvrFrameSteps::OverlappedPassedAt(Mark::kSignaled, i, At(at + 10000));
    WvrFrameSteps::OverlappedPassedAt(Mark::kCopied, i, At(at + 11000));
    WvrFrameSteps::OverlappedPassedAt(Mark::kOffered, i, At(at + 11001));
    WvrFrameSteps::OverlappedPassedAt(Mark::kTaken, i, At(at + 17000));
  }
  const std::string got = Stretch(72, 41 * 27800);
  CHECK_THAT(Has(got, "\"wakesMs\":null,\"paceMs\":null,\"refreshes\":[0,39,0,0],\"slowest\":null,\"worst\":27"));
}

int main() {
  AStretchSaysWhichStepMadeFramesLate();
  AStretchBlamesTheWaitOnlyForItsOwnPart();
  AStretchCountsLateFramesOnlyWhenItKnowsTheRateAndThePacing();
  AStretchSaysTheLongestStop();
  AStretchOfOverlappedFramesBlamesNoStep();
  CHECK_THAT(g_logged.empty());  // Only a page's own test is logged.
  SaysNoWakesWithOverlappedFramesInThePart();
  SaysHowLongEachSideTookToWake();
  LeavesOutStampsThatDoNotFit();
  TimesOverlappedFramesByTheirNumber();
  APartTooShortStillEnds();
  SaysEachStep();
  SaysNothingFromTooFewOrOnceStopped();
  LeavesOutFramesThePageDidNotDraw();
  std::puts("step times: 13 checks pass");
}
