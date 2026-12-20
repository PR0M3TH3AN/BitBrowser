# BitBrowser native menu

The address bar menu and the left Menu button in a world open the same Android view on separate browser-owned surfaces. The profile button opens the account section and the tray gear opens Settings. Page tools preserves the original page commands. The panel uses the menu study’s artwork, Ubuntu Sans, navy palette and cyan selection treatment. It contains no HTML, embedded BitLogin frame or injected page script.

## What lives where

- **Profile** shows the name, public key and picture reported by BitLogin. The clipboard action reads only the public key. Sign in, account switching and sign out open the existing BitLogin destinations. Profile editing and publishing still need a supported BitLogin flow.
- **Agents** offers conversations, computers and startup preferences. The actual thread list, pairing, approval and composer remain in BitPortal's trusted top-level client. World controls also has a direct shortcut.
- **Files** separates private files, public files and headset downloads. Both cloud locations open the Files chooser on BitLogin. The browser reads recent headset downloads locally, with management from the flat browser.
- **Wallet** and purchases are links to BitLogin. BitBrowser receives no balances, credentials or payment authority.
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

Do not treat this preview as a release or publish its APK to an installer feed.
