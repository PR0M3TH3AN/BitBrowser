// Which sites' saved data BitBrowser keeps (chromium 0061), and whom it answers yes.
#include <cstdio>

#include "wolvic/bitbrowser/nswp_kept_sites.h"

using bitbrowser::AnswersKept;
using bitbrowser::IsKeptSite;

static_assert(IsKeptSite("https://forge.bitblocks.network"));
static_assert(IsKeptSite("https://portal.bitblocks.network"));
static_assert(IsKeptSite("https://bitblocks.network"));
static_assert(IsKeptSite("https://home.bitblocks.network"));
static_assert(IsKeptSite("https://bitlogin.network"));
// By exact origin: nothing that only looks like ours.
static_assert(!IsKeptSite("http://forge.bitblocks.network"));
static_assert(!IsKeptSite("https://forge.bitblocks.network:8443"));
static_assert(!IsKeptSite("https://forge.bitblocks.network.example"));
static_assert(!IsKeptSite("https://example.bitblocks.network"));
static_assert(!IsKeptSite("https://example.com"));
static_assert(!IsKeptSite("null"));
static_assert(!IsKeptSite(""));

// Its own page: yes. In a private window, or as a frame in another's page: no.
static_assert(AnswersKept("https://forge.bitblocks.network", "https://forge.bitblocks.network", false));
static_assert(!AnswersKept("https://forge.bitblocks.network", "https://forge.bitblocks.network", true));
static_assert(!AnswersKept("https://bitlogin.network", "https://example.com", false));
static_assert(!AnswersKept("https://bitlogin.network", "https://portal.bitblocks.network", false));
static_assert(!AnswersKept("https://example.com", "https://example.com", false));

int main() { std::puts("Kept sites passed."); }
