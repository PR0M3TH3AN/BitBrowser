# K1.1: which SharedWorkers load in BitBrowser

BitLogin's K1.1 grid (docs/backlog/phone-sign-in-reliable.md in BitLogin beta). A sealed page: it loads
only files in this folder and talks to nothing else.

1. Copy `cryptoWorker.js` (and any chunk it imports) from a clean build of BitLogin beta into this folder.
2. Serve this folder over https at two origins: the BitLogin stand-in (A) and another site (B).
   Send A's files with `Content-Security-Policy: worker-src 'self'; connect-src 'self' wss:`,
   which BitLogin sends on its worker scripts too.
3. Open `A/index.html` top-level, and `B/frame.html?at=A/index.html` for the frame case.
4. Cases d and e both load the keeper's own script (d exactly as today; e as a plain module
   SharedWorker). Opened top-level at A, they are the first-party case, as on /headset/ and /connect/.
5. Each row says whether the worker answered a ping and whether `error` fired (case d doesn't answer
   pings: "loaded" means no error event in 8 s). Record each console line too.
6. Do the same in desktop Chromium as the control.
