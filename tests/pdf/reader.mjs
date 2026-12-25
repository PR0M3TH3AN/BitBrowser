// BitBrowser's PDF page in Chrome, with this script in the app's place. Offline.
//   NSWP=<checkout with playwright-core> CHROME=<chrome> node tests/pdf/reader.mjs <wolvic tree> [scratch folder]
// The scratch folder gets the made PDFs and the pictures. With LONG=<a pdf> that one is read
// from end to end and the memory of the page is written out; LONG=made makes one of 320 pages
// with a photograph on each.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, statSync, writeFileSync, existsSync, openSync, readSync } from "node:fs";
import { tmpdir } from "node:os";
import { basename, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const { chromium } = await import(pathToFileURL(join(process.env.NSWP, "node_modules/playwright-core/index.mjs")));
const tree = resolve(process.argv[2]), out = resolve(process.argv[3] || mkdtempSync(join(tmpdir(), "bb-pdf-")));
const home = join(tree, "app/src/main/assets/bitbrowser/pdf"), font = join(tree, "app/src/main/res/font/bb_ubuntu.ttf");

// Mozilla's files are Mozilla's, to the byte (from pdfjs-6.5.438-legacy-dist.zip), and what runs
// scripts inside PDFs isn't here.
const sha = file => createHash("sha256").update(readFileSync(file)).digest("hex");
const sums = readFileSync(new URL("pdfjs.sha256", import.meta.url), "utf8").trim().split("\n").map(line => line.split("  "));
for (const [sum, name] of sums) assert.equal(sha(join(home, "pdfjs", name)), sum, name);
const here = execFileSync("find", [".", "-type", "f"], { cwd: join(home, "pdfjs"), encoding: "utf8" }).trim().split("\n").map(f => f.slice(2)).sort();
assert.deepEqual(here, sums.map(([, name]) => name).sort());
assert(!here.some(name => /sandbox|quickjs/.test(name)));
for (const page of ["reader.html", "frame.html"]) {
  const text = readFileSync(join(home, page), "utf8");
  const script = text.slice(text.lastIndexOf("<script>") + 8, text.lastIndexOf("</script>"));
  assert(text.includes("'sha256-" + createHash("sha256").update(script).digest("base64") + "'"), page + ": the script's hash is stale");
}

// The page takes this one line out of the worker, which must be there once and be all there is.
assert.equal(readFileSync(join(home, "pdfjs/pdf.worker.mjs"), "utf8").match(/^(export|import) .*$/gm).join("\n"), "export { WorkerMessageHandler };");

const browser = await chromium.launch({ executablePath: process.env.CHROME, args: ["--host-resolver-rules=MAP * ~NOTFOUND", "--enable-precise-memory-info"] });

async function made(name, html, more = {}) {
  const page = await browser.newPage();
  await page.setContent(html);
  writeFileSync(join(out, name), await page.pdf({ format: "A4", printBackground: true, ...more }));
  await page.close();
  return join(out, name);
}
const words = Array.from({ length: 120 }, (_, i) => `Sentence ${i} about doors and worlds.`).join(" ");
const book = await made("book.pdf", `<style>h1{break-before:page}</style><p><a href="#c7">To seven</a> <a href="https://example.com/a?b=c">Out</a></p>`
  + Array.from({ length: 12 }, (_, i) => `<h1 id="c${i + 1}">Chapter ${i + 1}</h1><p>${words}</p>`).join(""));
const locked = fileURLToPath(new URL("locked.pdf", import.meta.url)); // the same book, its password "door"
const broken = join(out, "broken.pdf");
writeFileSync(broken, "<html>please sign in</html>");
// Chinese without its font inside, and a page with a script that would run on opening.
const plain = (extra, stream, font_) => {
  const parts = [`<</Type/Catalog/Pages 2 0 R${extra}>>`, "<</Type/Pages/Kids[3 0 R]/Count 1>>",
    "<</Type/Page/Parent 2 0 R/MediaBox[0 0 400 300]/Contents 4 0 R/Resources<</Font<</F 5 0 R>>>>>>",
    `<</Length ${stream.length}>>stream\n${stream}\nendstream`, font_,
    "<</Type/Font/Subtype/CIDFontType0/BaseFont/STSong-Light/CIDSystemInfo<</Registry(Adobe)/Ordering(GB1)/Supplement 2>>/DW 1000/FontDescriptor 7 0 R>>",
    "<</Type/FontDescriptor/FontName/STSong-Light/Flags 6/FontBBox[-25 -254 1000 880]/ItalicAngle 0/Ascent 880/Descent -120/CapHeight 880/StemV 93>>"];
  let text = "%PDF-1.7\n", at = [];
  parts.forEach((part, i) => { at.push(text.length); text += `${i + 1} 0 obj${part}endobj\n`; });
  const xref = text.length;
  return text + `xref\n0 ${parts.length + 1}\n0000000000 65535 f \n` + at.map(n => String(n).padStart(10, "0") + " 00000 n \n").join("")
    + `trailer<</Size ${parts.length + 1}/Root 1 0 R>>\nstartxref\n${xref}\n%%EOF`;
};
const chinese = join(out, "chinese.pdf"), scripted = join(out, "scripted.pdf");
writeFileSync(chinese, plain("", "BT /F 40 Tf 40 150 Td <4F60597D4E16754C> Tj ET",
  "<</Type/Font/Subtype/Type0/BaseFont/STSong-Light/Encoding/UniGB-UCS2-H/DescendantFonts[6 0 R]>>"));
writeFileSync(scripted, plain("/OpenAction<</S/JavaScript/JS(app.alert\\(1\\);app.launchURL\\('https://example.com'\\);)>>",
  "BT /F 40 Tf 40 150 Td (Quiet) Tj ET", "<</Type/Font/Subtype/Type1/BaseFont/Helvetica>>"));

/** Opens a PDF as the app does. `said` is what the page asked for, but for the bytes. */
async function reader(file, { width = 1104, height = 640, at = 0, kept = false } = {}) {
  const page = await browser.newPage({ viewport: { width, height } });
  const said = [], net = [], errors = [];
  // Anything that got past the page's policy. What the policy stops is announced too, as "csp".
  const outside = request => !/^(file|blob|data):/.test(request.url());
  page.on("requestfinished", request => { if (outside(request)) net.push(request.url()); });
  page.on("requestfailed", request => { if (outside(request) && request.failure().errorText !== "csp") net.push(request.url() + " " + request.failure().errorText); });
  page.on("console", line => { if (line.type() === "error") errors.push(line.text()); });
  page.on("pageerror", error => errors.push(String(error)));
  page.on("dialog", dialog => { errors.push("dialog"); dialog.dismiss(); });
  const handle = openSync(file, "r");
  await page.exposeFunction("__app", what => {
    const [verb, , one, two] = what.split(" ");
    if (verb === "part") {
      const from = +one, to = +two;
      assert(from >= 0 && to > from && to - from <= 1 << 20 && to <= statSync(file).size, what);
      const bytes = Buffer.alloc(to - from);
      readSync(handle, bytes, 0, to - from, from);
      return bytes.toString("base64");
    }
    if (verb === "asset") {
      const path = one === "ubuntu.ttf" ? font : join(home, "pdfjs", one);
      return existsSync(path) ? readFileSync(path).toString("base64") : "";
    }
    said.push(what);
    return null;
  });
  await page.goto(pathToFileURL(join(home, "reader.html")).href + "?file=" + encodeURIComponent("/Download/" + basename(file)));
  await page.evaluate(({ size, name, at, kept }) => {
    const { port1, port2 } = new MessageChannel();
    window.__port = port1;
    port1.onmessage = async ({ data }) => {
      const answer = await window.__app(data);
      if (data === "hello") {
        port1.postMessage(JSON.stringify({ saved: kept ? "yes" : "no" }));
        port1.postMessage(JSON.stringify({ size, name, page: at }));
      } else if (typeof answer === "string") {
        const bytes = Uint8Array.from(atob(answer), c => c.charCodeAt(0)), whole = new Uint8Array(bytes.length + 4);
        new DataView(whole.buffer).setUint32(0, +data.split(" ")[1]);
        whole.set(bytes, 4);
        port1.postMessage(whole.buffer, [whole.buffer]);
      }
    };
    dispatchEvent(new MessageEvent("message", { data: "pdf/1", origin: "https://menu.bitbrowser.invalid", ports: [port2] }));
  }, { size: statSync(file).size, name: basename(file), at, kept });
  await page.waitForSelector("iframe");
  const frame = page.frames()[1];
  return { page, frame, said, net, errors };
}
const drawn = (frame, n) => frame.waitForSelector(`.page[data-n="${n}"] canvas`, { timeout: 20000 });
const shot = (page, name) => page.screenshot({ path: join(out, name + ".png") });

{ // A book: drawn, moved through, its links, its words, its size, and what the page can't do.
  const { page, frame, said, net, errors } = await reader(book);
  await drawn(frame, 1);
  await frame.waitForSelector(".textLayer span");
  await shot(page, "open");
  assert.equal(await page.title(), "book.pdf");
  const count = +(await frame.textContent("#of")).replace("of ", "");
  assert(count >= 13);
  assert(await frame.$eval('.page[data-n="1"] canvas', c => {
    const px = c.getContext("2d").getImageData(0, 0, c.width, c.height).data;
    for (let i = 0; i < px.length; i += 4) if (px[i] < 100) return true;
    return false;
  }), "nothing was drawn");
  await frame.click('.page[data-n="1"] a[role=link]:not([title])');
  await frame.waitForFunction(() => +document.getElementById("at").value > 6);
  const seven = +(await frame.inputValue("#at"));
  await drawn(frame, seven);
  await frame.waitForFunction(n => document.querySelector(`.page[data-n="${n}"] .textLayer`)?.textContent.includes("Chapter 7"), seven);
  await page.waitForTimeout(1200);
  assert(said.includes("at " + seven), "the place wasn't told");
  await frame.click("#after");
  assert.equal(+(await frame.inputValue("#at")), seven + 1);
  await frame.fill("#at", "2");
  await frame.press("#at", "Enter");
  assert.equal(await frame.inputValue("#at"), "2");
  await frame.click("#bigger");
  assert.equal(await frame.textContent("#size"), "125 %");
  assert.equal(await frame.inputValue("#at"), "2", "a bigger page kept its place");
  await frame.waitForFunction(() => boxes[1].drawn === scaleOf(boxes[1]));
  await page.waitForTimeout(300);
  await shot(page, "bigger");
  await frame.click("#fit");
  await frame.fill("#at", "1");
  await frame.press("#at", "Enter");
  await drawn(frame, 1);
  await frame.click('a[title^="https://example.com"]');
  await page.waitForTimeout(100);
  assert(said.includes("link https://example.com/a?b=c"));
  await page.evaluate(() => __port.postMessage('{"note":"Leave VR to open links from a PDF."}'));
  await frame.waitForSelector("#note", { state: "visible" });
  await frame.click("#save");
  await page.waitForTimeout(100);
  assert(said.includes("save"));
  await page.evaluate(() => __port.postMessage('{"saved":"yes"}'));
  await frame.waitForFunction(() => document.getElementById("save").disabled);
  const canvases = await frame.$$eval("canvas", all => all.length);
  assert(canvases <= 5, canvases + " pages kept drawn");
  // As the page's own script: what a debugger evaluates isn't held by the page's policy.
  const windows = page.context().pages().length;
  const loose = await frame.evaluate(probe => new Promise(done => {
    addEventListener("probed", event => done(event.detail), { once: true });
    const script = document.createElement("script");
    script.src = URL.createObjectURL(new Blob([`(async () => {${probe}})().then(got => dispatchEvent(new CustomEvent("probed", { detail: got })))`]));
    document.head.append(script);
  }), `
    const got = [];
    try { await fetch("https://example.com/"); got.push("network"); } catch { }
    try { await fetch(location.href); got.push("files"); } catch { }
    try { localStorage.setItem("a", 1); got.push("storage"); } catch { }
    try { parent.document.title; got.push("the page around it"); } catch { }
    try { if (window.open("https://example.com/")) got.push("a window"); } catch { }
    try { (0, eval)("1"); got.push("eval"); } catch { }
    try { top.location = "https://example.com/"; got.push("the tab"); } catch { }
    await new Promise(done => { const image = new Image(); image.onload = () => { got.push("a picture"); done(); }; image.onerror = done; image.src = "https://example.com/a.png"; });
    return got;
  `);
  assert.deepEqual(loose, [], "the frame can reach: " + loose);
  assert.equal(page.context().pages().length, windows);
  await frame.evaluate(() => { setTimeout(() => { location = "https://example.com/?words"; }); });
  await page.waitForTimeout(500);
  assert.deepEqual(net.filter(url => !url.startsWith("chrome-error")), [], "something went to the network");
  assert(page.url().startsWith("file:"));
  await page.close();
}
{ // Opened again: where it was left.
  const { page, frame, errors } = await reader(book, { at: 9, kept: true });
  await drawn(frame, 9);
  assert.equal(await frame.inputValue("#at"), "9");
  assert(await frame.isDisabled("#save"));
  assert.deepEqual(errors, []);
  await page.close();
}
{ // Locked: a wrong word, then the right one.
  const { page, frame } = await reader(locked);
  await frame.waitForSelector("#word", { state: "visible" });
  await shot(page, "locked");
  await frame.fill("#word", "window");
  await frame.press("#word", "Enter");
  await frame.waitForFunction(() => document.getElementById("line").textContent.startsWith("That password") && !document.getElementById("locked").hidden);
  await frame.fill("#word", "door");
  await frame.press("#word", "Enter");
  await drawn(frame, 1);
  await page.close();
}
{ // Not a PDF: said, and the file can still be had.
  const { page, frame } = await reader(broken);
  await frame.waitForFunction(() => document.getElementById("head").textContent.includes("can’t be shown"));
  assert(await frame.isVisible("#save2"));
  await shot(page, "broken");
  await page.close();
}
{ // Words before there is a file.
  const { page, frame } = await reader(chinese);
  await drawn(frame, 1);
  await frame.waitForFunction(() => document.querySelector(".textLayer")?.textContent.includes("你好世界"));
  await shot(page, "chinese");
  await page.close();
}
{ // A PDF's own script doesn't run.
  const { page, frame, said, net, errors } = await reader(scripted);
  await drawn(frame, 1);
  await page.waitForTimeout(500);
  assert.deepEqual([net, errors, said.filter(what => what.startsWith("link"))], [[], [], []]);
  await page.close();
}
for (const [width, height] of [[1104, 608], [1413, 778], [800, 340], [600, 400], [480, 760]]) { // Nothing leaves the bar.
  const { page, frame } = await reader(book, { width, height });
  await drawn(frame, 1);
  const out_ = await frame.$$eval("#bar > *", all => all.filter(e => e.offsetParent && (e.getBoundingClientRect().left < 0 || e.getBoundingClientRect().right > innerWidth)).map(e => e.id));
  assert.deepEqual(out_, [], `${width}x${height}`);
  if (width === 480) await shot(page, "narrow");
  await page.close();
}
if (process.env.LONG) {
  const long = process.env.LONG !== "made" ? process.env.LONG : await made("long.pdf", `<style>div{break-after:page}img{width:100%}</style><body><script>
    const canvas = document.createElement("canvas"), c = canvas.getContext("2d");
    canvas.width = 1600; canvas.height = 1000;
    for (let n = 1; n <= 320; n++) {
      for (let i = 0; i < 400; i++) { c.fillStyle = "hsl(" + (n * 7 + i) % 360 + " 60% " + (20 + (i * n) % 60) + "%)"; c.beginPath(); c.arc(i * 97 % 1600, i * n * 31 % 1000, 90, 0, 7); c.fill(); }
      document.body.insertAdjacentHTML("beforeend", "<div><h1>Page " + n + "</h1><img src=" + canvas.toDataURL("image/jpeg", .9) + "><p>${words}</p></div>");
    }
  <\/script>`);
  const { page, frame } = await reader(long);
  const cdp = await browser.newBrowserCDPSession();
  const memory = async () => { // every page process, shared memory counted once, in MB
    const ids = (await cdp.send("SystemInfo.getProcessInfo")).processInfo.filter(p => p.type === "renderer").map(p => p.id);
    return Math.round(ids.reduce((sum, id) => { try { return sum + +/^Pss:\s+(\d+)/m.exec(readFileSync(`/proc/${id}/smaps_rollup`, "utf8"))[1]; } catch { return sum; } }, 0) / 1024);
  };
  let started = Date.now();
  await drawn(frame, 1);
  const first = Date.now() - started, count = await frame.$$eval(".page", all => all.length), start = await memory();
  let most = start;
  started = Date.now();
  for (let n = 1; n <= count; n++) {
    await frame.evaluate(n => go(n), n);
    await drawn(frame, n);
    if (n % 5 === 0) most = Math.max(most, await memory());
  }
  console.log(`${basename(long)}: ${count} pages, ${(statSync(long).size / 1e6).toFixed(1)} MB; first page after ${first} ms; `
    + `${Math.round((Date.now() - started) / count)} ms a page; memory ${start} MB at first, ${most} MB at most, ${await memory()} MB at the end; `
    + `${await frame.$$eval("canvas", all => all.length)} canvases left`);
  await page.close();
}
await browser.close();
console.log("The PDF page passed. Pictures in " + out);
