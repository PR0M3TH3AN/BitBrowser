# BitBrowser native menu

The browser dock and the left Menu button in a world open the same Android view on separate browser-owned surfaces. The profile button opens the account section. The dock's Menu button opens Settings with the full navigation rail available. Page tools preserves the original page commands. The panel uses the menu study’s artwork, Ubuntu Sans, navy palette and cyan selection treatment. The menu controls are native. BitAgents uses its own top-level browser surface inside the menu. There is no embedded BitLogin frame or injected page script.

## Main window and dock

Wolvic patch 0102 uses the browser's existing Android widgets and the current page surface. The sample world, fox, conversations and account data in the design study are illustrative. Websites still draw their own content. The address bar shows the current URL and the profile button uses the existing BitLogin account picture or a person icon.

Patch 0104 refines the window and dock on top of 0102. New windows default to 800 × 340. The 800 × 450 preset remains available, and restored windows retain their saved size. The default single window curves through about 34° at its original width. Multiple windows keep the tighter wrap and flat mode remains available. The smaller door and dock artwork use the original menu vectors. Gradients and highlights are static Android drawables.

- The default top strip has the BitBrowser door, page titles and favicons, close controls, a new tab button, tab overview and full screen. The strip follows the focused window and keeps the selected tab in view. Private mode has a separate set of tabs.
- The navigation bar below the page provides Back, Forward, Reload or Stop, Home, address entry, site controls, dictation when available, bookmarking, downloads and profile. The existing site indicators, permissions, autocomplete provider and keyboard are retained. Older suggestion results and profile images are discarded when the user switches tabs.
- Browser opens the browser section or returns to the page from a menu. BitAgents, Files, Wallet and Phone open their corresponding native sections. Menu opens Settings. The grip under the dock moves the front window. The clock follows the system time format. The dock shows Wi-Fi and the headset battery. Hover over the battery for the available headset and controller percentages. Charging replaces the battery fill with a bolt.
- In private mode the dock keeps Private, Phone and Menu. Profile and downloads are omitted. Only the flat browser menu permits switching sections through the dock while a dialog is open. Permission and other dialogs retain their input restrictions.
- Settings → Display & comfort provides Bottom dock and Tab position. The defaults are shown and above the page. Existing saved preferences take precedence. With the dock hidden, use Menu beside the address bar to restore it. Full screen, kiosk mode, the keyboard and immersive worlds retain their own controls.

After applying the patches run `python3 tests/window/check.py /path/to/patched-wolvic` from BitBrowser and include `BitMenuStateTest` and `DockPowerTest` in the shell tests.

### Quest checks for the window

1. Check a new wide window, a restored 16:9 window, flat mode and two side-by-side windows. Confirm the clock fits in 12- and 24-hour modes, controller readings disappear when unavailable and the charging icon changes. Try both fresh settings and saved tab and dock preferences. Hide the dock, reopen it from the address menu, change tab location and restart. Check the grip, text size and pointer targets at the nearest and farthest window distances.
2. Open enough tabs to scroll. Switch windows, resize, close the current and last tabs, select from overview and try full screen and Back. Confirm only the focused tab is highlighted and no panels cover each other.
3. Type quickly, switch tabs, and verify suggestions and the keyboard follow focus. Test Stop, Reload, bookmark state, downloads and the signed-out and signed-in profile buttons. Use a disposable account.
4. Switch sections with the dock and return to the page. Test private mode, a pending site permission dialog, headset sleep, Phone dismissal, and returning from WebXR. Confirm private mode never shows a prior picture, tab or download name.

## What lives where

- **Profile** shows the name, public key and picture reported by BitLogin. Account options and a public share card are native. The card displays the full public key, copies just that key, and draws a Nostr profile QR locally. The name is omitted from this card because it can be the login fallback. A change of account returns to the profile overview. Sign in, account switching and sign out open the existing BitLogin destinations. Open Edit public profile to load the independent account page. Its public form can be edited from Profile → Edit here, Browser → Page actions, or the Profile button above the VR panel. Review sends the draft to that same page. The last publication press and signing stay in BitLogin.
- **BitAgents** opens the shared BitPortal workspace directly under the browser’s origin strip. Use the same thread list, projects, message tools and composer as on the site. **Quick chat** switches to the smaller native conversation view. The navigation-only chooser on an existing VR website panel is separate.
- **Files** opens BitLogin Files inside the menu, with no tab (see [our apps as panels](#our-apps-as-panels)). **On this headset** in its bar opens the list of downloads: a paginated list of downloads. Documents, Images and Archives filter by filename. Select a row to review its status, size, date and source. Android DownloadManager supplies the history. On Android 10 and later the menu also queries the primary Downloads collection for published rows owned by this app, including completed browser-created saves. Matching MediaStore IDs collapse duplicate entries. The view reads metadata only and requests no extra permissions. The flat browser can open the existing download manager for history entries. Over a page of a world, the native menu still shows up to 24 private and public filenames and folders of that page. Decryption, contents and changes remain on the site.
- **Wallet** opens BitLogin's wallet inside the menu in the same way. BitBrowser draws no balance and receives no balances, credentials or payment authority.
- **Browser** has tabs, private browsing, bookmarks, history, downloads and page tools. World controls retains Resume, history when available, Leave VR, BitAgents, tabs, microphone revocation, saving and reporting.
- **Phone** uses the existing movable OpenXR passthrough layer. It is independent of the menu texture and follows the headset. Done, Back, timeout, switching sections and pausing end the manual preview. Scan QR goes to the trusted BitLogin page, which still requires the scan gesture. Viewing a phone never calls the scan API.
- **Settings** groups quick settings, privacy, display, controls, search, advanced and help. Detailed options still use the existing native dialogs.
- **Updates** checks the existing development feeds in the flat browser and shows progress, verification, errors and install consent. Leaving the screen cancels a menu download. The OS still confirms installation. Startup prompts and the installer are separate.

Private browsing omits Profile, BitAgents, Files, Wallet and the sign-in scan shortcut from this menu. It does not change the permissions granted to any origin.

## Our apps as panels

BitAgents, Files and Wallet are one family (wolvic 0159): side by side in the dock and in the menu's list, the same bar in the same place, no tab. They come from one list, `MenuPanel`: page, name, sign, address, and how long the page is kept. A fourth is a line there, a page in `BitMenuState` and a button in the dock.

- **Files and Wallet** are BitLogin's own pages, `https://bitlogin.network/connect/?in=menu#files` and `#wallet`. `?in=menu` asks for the layout without a site header and gives no right. The panel shows only addresses of `/connect/` itself; any other ends it. Deciding, signing and paying are BitLogin's own screens.
- **Back** goes out of a folder or a form first, then closes the menu.
- **After the menu closes** a page stays, hidden: BitAgents for 30 minutes, Files and Wallet for 10. In a world, Menu returns to the one used last if its page is still open.
- **Before BitBrowser closes one it asks it** `agents-holds/1`, from `https://menu.bitbrowser.invalid`. An empty text means nothing would be lost. While the answer is `paying`, the page is not closed by time, short memory, private browsing or cleared data; it is only out of reach then. No answer leaves the page open, for 30 minutes at most, or 5 once private browsing has begun.
- **The engine freezes a page after a minute out of sight.** So the first question comes after 45 seconds and each one wakes the page for up to 2 seconds. While it is paying or sending it is asked every 30 seconds, and so keeps running.
- When BitBrowser itself ends, everything ends. A payment must be picked up at the next opening; that is BitLogin's part.
- **A link to another site** opens in a tab behind the panel (wolvic 0161). It loads when the tab is chosen; a line says that it opened, for four seconds at the panel's lower edge and then under the address. The panel stays.
- **A file to save:** the question stands in front of the panel, over a world too. A line says when the file is on its way, and another when it is saved or couldn't be, while the panel is open.
- **Wallet waits.** Until a payment has been seen to survive a closed menu, `MenuPanel.sWalletOpens` is false and its button opens the menu's own Wallet page.
- If a page doesn't open: **Try again**, in the same place. **Open in a tab** is there too, outside a world.

## Shared BitAgents workspace

Wolvic patch 0113 opens the exact https://portal.bitblocks.network/agents/ document in a dedicated Chromium session using the normal browser profile. Its 1104 × 608 surface sits below a 68-unit menu strip. There is no extra browser tab. In a world, Menu opens this workspace directly if it was the last thing open in the menu and its page is still kept (wolvic 0156). Resume and Leave VR stand in its bar there, apart from each other, in place of the gear, the clock and the battery; the BitAgents settings are also under Settings, Search & startup. The site draws its own content and controls, including thread titles. This mode does not open the native conversation channel. The browser owns the origin, settings, Quick chat and close controls.

A recent press can open a separate BitLogin approval at https://bitlogin.network/connect/ in that space. The original document remains its opener. Back can dismiss approval and return to the workspace. Input and display require a matching document and the original focused, non-private browser session. If display is unavailable or loading fails, the menu falls back to Quick chat.

## Native conversations (Quick chat)

Patch 0112 styles this fallback with BitPortal’s palette and adds local provider and text filters. Filtering retains the original thread indices. The limits below apply to Quick chat only.

Wolvic patch 0107 adds [the conversation interface](conversations.md) on top of 0106. The dock and world menu can start this view from an ordinary page. It creates a short-lived, top-level Chromium document for the BitPortal client while this view is active. It never adds a tab to the window, displays page pixels, injects JavaScript, requests a grant or reads other tabs. A matching BitPortal build, an existing sign-in with message access and a paired computer are required. No connection is opened in private browsing.

The menu shows up to 24 current threads with provider and state. It uses generic row numbers because titles can contain private prompts. Choosing a row requests up to 16 recent plain-text messages, with each line limited to 2048 characters. Sender labels distinguish this device from other user entries. Switching sections, closing the menu or losing access discards the unsent draft and releases the connection. It also expires five minutes after connection, selection or send. Check a thread before trying a send again if delivery is uncertain.

The full client still handles setup, permissions, attachments and advanced controls. Opening it from Computers is optional for a visitor with an existing connection. The native menu does not send commands, approve requests or display tool events.

## Service panels

Wolvic patch 0106 gives the focused Wallet, Files and BitAgents pages a dedicated Android menu. On the exact matching page, press the dock icon directly or use the corresponding button on the panel address bar. A normal HTTPS site retains its generic page actions. The menu identifies the source site and can only return a choice to that same document. With a different tab in front, the section offers a separate, explicit handoff. In flat browsing this reuses an existing normal tab at the exact destination when possible. A popup is never selected as a reusable tab.

In VR the menu takes the place of the active panel and address bar until it closes. The browser keeps the original document current, stops dictation and moves keyboard and controller input to the menu. Closing the menu restores the original surface. Navigation, withdrawal, closing, leaving a section and changing accounts invalidate old choices. The page itself must also validate each selection.

The 0106 choices need a participating foreground client. Sign-in, payments, file contents and pairing still use the original website. An older client may offer no choices. The menu then explains how to return to the site or retry.

## File picker

Wolvic patch 0114 replaces the upload list with a 1040 × 680 native gallery in tabs, worlds and the BitAgents menu. **Grid** shows three columns with 175 dp tall previews. **Large** shows two with 268 dp tall previews. Images fit inside their tiles without a square crop. The name, modification time when available, clip duration and file size distinguish similar items.

Press a tile to select it, then **Choose** to return the selection to the requesting page. With single selection, another tile replaces the first. With multiple selection, files are returned in selection order. Pressing a selected tile clears it. **Headset files** opens the system picker as a separate way to choose. **Cancel** dismisses the request.

The gallery retains the existing media permission and site file filters. It lists readable captures and downloads newest first. The browser loads previews on two workers and drops obsolete requests as views are recycled. It adds no persistent thumbnail cache.

On a headset, test single and multiple selection, long filenames, portrait photos, screenshots and recordings. Switch sizes after scrolling, then cancel and reopen. Check a denied media permission, system picker return, controller hover and scroll, and returning focus to the BitAgents composer. Use a test page and disposable files for confirmation checks.

## Device acceptance checks

Use a separate test build and test identity. This patch has no physical headset qualification yet.

1. Open each entry point in a normal tab and a private tab. Test controller hover, select, scroll, Back, switching windows and reopening. Confirm there is no personal information in the private menu.
2. In a world, verify the browser owns input while the menu is up. Test Resume, Back, Leave VR, tabs, saving, report and microphone controls. Switch to a BitAgents conversation and return.
3. Check Phone alignment and grip movement. Cancel it in each supported way. Verify the view-only path does not request camera access. Test trusted QR with consent granted, denied and cancelled.
4. Open settings details, then return to the previous section. Confirm the startup options survive restart.
5. On the test feed exercise offline, current, cancelled and rejected packages. Confirm only a matching package reaches Android after an explicit Install action. Verify restart and tab restoration.

6. Compare a test account’s public key against both the clipboard and decoded QR payload. The QR should contain only the Nostr URI for its npub. Change accounts and sign out with the card open. Confirm the old card disappears and no fallback login name appears on the card.
7. Save HTML, PDF and ZIP samples from the desktop fixture described in [the download test](../tests/blob-download/README.md) using the headset. Check the same bytes in Android Downloads and the correct filters in Files. Confirm no pending, cancelled or other-app rows appear. Refresh after completing a save. Verify paging, file details and return to the same page. Test unavailable storage.
8. With a draft in BitAgents, toggle its startup preference and resume it. Verify the draft survives, no second tab appears in flat mode, and the new preference takes effect at the next launch. Check the Voice input page with the headset permission allowed and denied. Opening the page should never request audio.
9. In VR, open BitAgents from the browser, type a draft and press the controller Menu button to put away the panel. Reopen BitAgents from world controls. Verify the same thread and draft return with keyboard and dictation idle. Repeat from Search and with a thread expanded. Dismissing the chooser alone should keep the current editor. Switching threads should release it.
10. While the panel is away, unlink the computer or sign out in another tab. Verify reopening and relinking cannot recover the draft. Check that private browsing never offers the normal panel.
11. In VR, press Wallet, Files or Threads above an active panel with the keyboard showing. Check that only the native menu is drawn in front of the world, with no old page or address bar intercepting the controller. Test Return, Close, a URL change, a withdrawn list, a silent client and a pending dictation result. Repeat with an unrelated HTTPS page.
12. In flat mode, open Wallet and Files from the dock. No tab may open. Open a folder, press Back twice: first out of the folder, then out of the menu. With a small payment under way close the menu, wait two minutes and open Wallet again: the payment must be done, once. Turn Wi-Fi off and open Files anew: Try again, no tab. Check that switching back reuses a normal tab and ignores private windows and popups.

13. Filter by Claude and search by state. Confirm the visible thread keeps its original number, a non-match offers no target and a withdrawn list clears search. Check that the BitBrowser button returns to the menu.
14. Open an unrelated page, select BitAgents in the dock, switch to Quick chat, and check that neither browser tab count nor page URL changes. Choose a thread on a test computer, scroll the history, type and return to Threads. Confirm the keyboard closes. Verify Send on a disposable fixture only, including double presses, slow replies and an account change. Switch to Computers and back, leave VR, sleep the headset and try a private window. Check for stale text or unexpected browser windows.

15. Compare the dock workspace with the BitAgents website at the same size. In flat mode and VR, test scrolling, keyboard focus, project and model pickers, microphone denial, file selection and cancellation, download confirmation and Back. Wait over 20 seconds before opening BitLogin. Confirm the origin changes and closing it restores the original workspace. Check that leaving the menu removes the surface and keyboard.

Only a browser-opened, non-private website panel still at the exact BitAgents address can resume as in step 9. Its existing tab goes inactive while hidden. The browser saves no thread or draft for recovery. Closing or reclaiming the tab can lose the draft. Leaving VR ends the shortcut and returns tab handling to the flat browser.

## Page actions

The matching BitLogin and BitPortal web builds are required. See [the local convention](page-actions.md). In normal browsing, open the source page and press Browser → Page actions. In a world use the service button or Menu on the address bar above the panel. The dedicated page view lists the committed origin. Returning, closing, changing accounts or switching pages ends the request. If the page does not participate, the normal website remains available.

For a headset check, sign in with a disposable test account on the matching site. Check native keyboard focus, cancellation, privacy and stale actions in flat and immersive modes. Edit the public profile and stop at review. Select a thread while its list refreshes, then repeat after changing accounts. In Files test empty, locked, public and private folders. In Wallet only navigate to a form, then go back. No payment is required. Confirm a regular HTTPS page without actions always has its usual escape route.

Do not treat this preview as a release or publish its APK to an installer feed.
