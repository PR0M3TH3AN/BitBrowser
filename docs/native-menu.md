# BitBrowser native menu

The address bar menu and the left Menu button in a world open the same Android view on separate browser-owned surfaces. The profile button opens the account section and the tray gear opens Settings. Page tools preserves the original page commands. The panel uses the menu study’s artwork, Ubuntu Sans, navy palette and cyan selection treatment. It contains no HTML, embedded BitLogin frame or injected page script.

## What lives where

- **Profile** shows the name, public key and picture reported by BitLogin. Account options and a public share card are native. The card displays the full public key, copies just that key, and draws a Nostr profile QR locally. The name is omitted from this card because it can be the login fallback. A change of account returns to the profile overview. Sign in, account switching and sign out open the existing BitLogin destinations. Open Edit public profile to load the independent account page. Its public form can be edited from Profile → Edit here, Browser → Page actions, or the Menu button above the VR panel. Review sends the draft to that same page. The last publication press and signing stay in BitLogin.
- **Agents** offers conversations, computers, startup preferences and a Voice input page showing the headset microphone grant. The flat menu resumes the most recent exact Agents tab when present. Changing startup behavior here leaves running conversations open. Show threads on the focused Agents tab or Menu above the VR panel lists up to 24 visible rows by number, provider and status. Expanded chat offers Show thread list. Selecting a thread releases the previous editor. Pairing, approvals and the composer remain in the client. World controls also has a direct shortcut.
- **Files** opens to a paginated list of downloads. Documents, Images and Archives filter by filename. Select a row to review its status, size, date and source. Android DownloadManager supplies the history. On Android 10 and later the menu also queries the primary Downloads collection for published rows owned by this app, including completed browser-created saves. Matching MediaStore IDs collapse duplicate entries. The view reads metadata only and requests no extra permissions. The flat browser can open the existing download manager for history entries. BitLogin Files opens the shared cloud chooser. Use Browse this folder on that page, or Menu in VR, to view up to 24 private and public filenames and folders in the native menu. Decryption, contents and changes remain on the site.
- **Wallet** and purchases open BitLogin. Wallet actions on the active wallet page shows the currently available navigation buttons for funding, receiving, invoice entry or mint setup. BitBrowser receives no balances, credentials or payment authority.
- **Browser** has tabs, private browsing, bookmarks, history, downloads and page tools. World controls retains Resume, history when available, Leave VR, Agents, tabs, microphone revocation, saving and reporting.
- **Phone** uses the existing movable OpenXR passthrough layer. It is independent of the menu texture and follows the headset. Done, Back, timeout, switching sections and pausing end the manual preview. Scan QR goes to the trusted BitLogin page, which still requires the scan gesture. Viewing a phone never calls the scan API.
- **Settings** groups quick settings, privacy, display, controls, search, advanced and help. Detailed options still use the existing native dialogs.
- **Updates** checks the existing development feeds in the flat browser and shows progress, verification, errors and install consent. Leaving the screen cancels a menu download. The OS still confirms installation. Startup prompts and the installer are separate.

Private browsing omits Profile, Agents, Files, Wallet and the sign-in scan shortcut from this menu. It does not change the permissions granted to any origin.

## Device acceptance checks

Use a separate test build and test identity. This patch has no physical headset qualification yet.

1. Open each entry point in a normal tab and a private tab. Test controller hover, select, scroll, Back, switching windows and reopening. Confirm there is no personal information in the private menu.
2. In a world, verify the browser owns input while the menu is up. Test Resume, Back, Leave VR, tabs, saving, report and microphone controls. Switch to an Agents conversation and return.
3. Check Phone alignment and grip movement. Cancel it in each supported way. Verify the view-only path does not request camera access. Test trusted QR with consent granted, denied and cancelled.
4. Open settings details, then return to the previous section. Confirm the startup options survive restart.
5. On the test feed exercise offline, current, cancelled and rejected packages. Confirm only a matching package reaches Android after an explicit Install action. Verify restart and tab restoration.

6. Compare a test account’s public key against both the clipboard and decoded QR payload. The QR should contain only the Nostr URI for its npub. Change accounts and sign out with the card open. Confirm the old card disappears and no fallback login name appears on the card.
7. Save HTML, PDF and ZIP samples from the desktop fixture described in [the download test](../tests/blob-download/README.md) using the headset. Check the same bytes in Android Downloads and the correct filters in Files. Confirm no pending, cancelled or other-app rows appear. Refresh after completing a save. Verify paging, file details and return to the same page. Test unavailable storage.
8. With a draft in Agents, toggle its startup preference and resume it. Verify the draft survives, no second tab appears in flat mode, and the new preference takes effect at the next launch. Check the Voice input page with the headset permission allowed and denied. Opening the page should never request audio.
9. In VR, open Agents from the browser, type a draft and press the controller Menu button to put away the panel. Reopen Agents from world controls. Verify the same thread and draft return with keyboard and dictation idle. Repeat from Search and with a thread expanded. Dismissing the chooser alone should keep the current editor. Switching threads should release it.
10. While the panel is away, unlink the computer or sign out in another tab. Verify reopening and relinking cannot recover the draft. Check that private browsing never offers the normal panel.

Only a browser-opened, non-private panel still at the exact Agents address can resume this way. Its existing tab goes inactive while hidden. The browser saves no thread or draft for recovery. Closing or reclaiming the tab can lose the draft. Leaving VR ends the shortcut and returns tab handling to the flat browser.

## Page actions

The matching BitLogin and BitPortal web builds are required. See [the local convention](page-actions.md). In normal browsing, open the source page and press Browser → Page actions. In a world use Menu on the address bar above the panel. The dedicated page view lists the committed origin. Returning, closing, changing accounts or switching pages ends the request. If the page does not participate, the normal website remains available.

For a headset check, sign in with a disposable test account on the matching site. Check native keyboard focus, cancellation, privacy and stale actions in flat and immersive modes. Edit the public profile and stop at review. Select a thread while its list refreshes, then repeat after changing accounts. In Files test empty, locked, public and private folders. In Wallet only navigate to a form, then go back. No payment is required. Confirm a regular HTTPS page without actions always has its usual escape route.

Do not treat this preview as a release or publish its APK to an installer feed.
