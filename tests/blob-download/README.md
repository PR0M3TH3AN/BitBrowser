# Browser-created file downloads

Chromium 0039 and Wolvic 0097 belong together. The old Chromium delegate calls the last registered session with a URL and returns true. InProgressDownloadManager then cancels the producer and discards the original stream. Android cannot open that blob URL. An immersive panel also has no WindowWidget external-response handler.

The paired change leaves the bytes with Chromium. On an activated, top-level, same-origin blob download the originating tab asks its browser shell for a destination. The shell checks the visible owner, displays a plain-text filename, and requests a pending Android Downloads row on approval. Chromium uses that row as both intermediate and final destination and publishes through its standard Android download path. The shell never reads the bytes or sends page code a file path. Cancelling, losing the owner or changing documents fails closed. Other download schemes keep the existing path.

The browser requires actual user activation when the anchor is clicked. Prepare the transfer first, then let the visitor press Save while the bytes are available. If activation has expired during an asynchronous fetch, present Save again. There is no site exception.

## Desktop fixture

With Playwright and its Chromium binary already installed, run `node tests/blob-download/check.cjs`. It intercepts the test address locally and denies all other requests. It compares the suggested names and saved bytes for three synthetic HTML, PDF and ZIP files. This checks the web fixture only. The adapter tests live in `BlobSaveTest.java` in patch 0097.

## Acceptance on Android 10 or later

1. Build both patches together. The previous AAR can compile the shell but lacks the new callback. No APK built against the previous AAR can fix this issue.
2. Serve this folder on a trusted HTTPS test origin. Test in a normal tab and an immersive panel, including with another tab created afterward. Each Save must prompt in its own context. Verify the panel receives input again after confirming or cancelling.
3. Compare each downloaded file to the decoded base64 in the fixture. Save a duplicate and check the first copy remains unchanged. Look in Android Downloads. Use Files → All downloads and Refresh to check the saved rows. The older DownloadManager history alone can omit MediaStore rows.
4. Cancel and try Back, timeout, closing the source, navigation while prompting and taking the headset off. Confirm no partial file becomes public. Verify a background tab, cross-origin frame and unactivated click cannot save. Confirm regular HTTPS downloads still use the existing route.
5. Repeat with Agents after the encrypted transfer finishes. Check that only the expected saved file appears and no private URL, name or contents appear in app logs.

This work does not add a site API, grant file permissions, open downloads automatically, or initiate an installer.
