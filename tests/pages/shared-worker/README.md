# K1.1: which SharedWorkers load in BitBrowser

BitLogin's K1.1 grid (docs/backlog/phone-sign-in-reliable.md in BitLogin beta). A sealed page: it loads
only files in this folder and talks to nothing else.

1. Copy `cryptoWorker.js` (and any chunk it imports) from a clean build of BitLogin beta into this folder.
2. Serve this folder over https at two origins: the BitLogin stand-in (A) and another site (B).
   Send A's files with `Content-Security-Policy: worker-src 'self'` to match BitLogin.
3. Open `A/index.html` top-level, and `B/frame.html?at=A/index.html` for the frame case.
4. Each row says whether the worker answered a ping and whether `error` fired (case d doesn't answer
   pings: "loaded" means no error event in 8 s). Record each console line too.
5. Do the same in desktop Chromium as the control.
