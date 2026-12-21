// Offline layout and navigation checks. Run from the BitBrowser root with
// NSWP pointing to a checkout with playwright-core installed.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { pathToFileURL } from "node:url";

const { chromium } = await import(pathToFileURL(join(process.env.NSWP, "node_modules/playwright-core/index.mjs")));
const pageFile = process.argv[2] || "brand/home/index.html";
assert.deepEqual(readFileSync(pageFile), readFileSync("brand/home/index.html"));
const base = pathToFileURL(pageFile).href;
const browser = await chromium.launch({
  executablePath: process.env.CHROME,
  args: ["--disable-background-networking", "--host-resolver-rules=MAP * ~NOTFOUND"],
});
const shots = process.env.HOME_SHOTS;
const sizes = [
  [800, 340], [750, 500], [825, 550], [900, 600], [800, 450],
  [1024, 576], [1200, 510], [1280, 720], [1440, 900], [1600, 680],
  [1920, 1080], [480, 760], [390, 700],
];
try {
  const page = await browser.newPage({ reducedMotion: "reduce" });
  const errors = [];
  page.on("pageerror", e => errors.push(e.message));
  await page.route(/^https?:/, route => route.fulfill({ contentType: "text/html", body: "Offline destination" }));
  await page.addInitScript(() => {
    const names = ["BitPortal", "The Forge", "Plaza", "Architecture", "Night Garden", "City Lights"];
    const sites = ["portal.bitblocks.network", "forge.bitblocks.network", "portal.example", "architecture.example", "garden.example", "city.example"];
    const recent = names.map((title, i) => ({ title, url: "https://" + sites[i] + "/" }));
    const count = Number(location.search.slice(1));
    // The door goes to Cyberspace, so a recent visit there gets no button of its own.
    recent.unshift({ title: "Cyberspace", url: "https://portal.bitblocks.network/walk/cyberspace/#q=x" });
    window.BITBROWSER_PLACES = { recent: recent.slice(0, count + 1) };
    if (count === 7) {
      window.BITBROWSER_DOOR = { url: "https://room.example/" };
      window.BITBROWSER_SEARCH = { name: "Other", url: "https://search.example/?q=BITBROWSERQUERY" };
    }
  });
  for (const count of [0, 2, 4, 6]) {
    await page.goto(base + "?" + count);
    for (const [width, height] of sizes) {
      await page.setViewportSize({ width, height });
      await page.waitForFunction(h => document.body.clientHeight === h, height, { timeout: 3000 });
      const result = await page.evaluate(() => {
        const boxes = [...document.querySelectorAll("#door,#q,#cs,.place")];
        const bad = boxes.filter(el => {
          const r = el.getBoundingClientRect();
          return r.x < 0 || r.right > innerWidth || r.y < 0 || r.bottom > innerHeight ||
            r.width < 44 || r.height < 44 || !el.contains(document.elementFromPoint(r.x + r.width/2, r.y + r.height/2));
        });
        return {
          cut: [...document.querySelectorAll(".place .host")]
            .filter(el => el.scrollHeight > el.clientHeight + 1 || el.scrollWidth > el.clientWidth + 1).map(el => el.textContent),
          spill: [...document.querySelectorAll(".place")].filter(el => el.querySelector(".words").getBoundingClientRect().height > el.clientHeight).length,
          bad: bad.map(el => el.id || el.className),
          controls: boxes.length,
          overflow: document.body.scrollHeight > innerHeight + 1 || document.body.scrollWidth > innerWidth + 1,
          margin: Math.round(innerHeight - boxes.at(-1).getBoundingClientRect().bottom),
          font: parseFloat(getComputedStyle(document.querySelector("#q")).fontSize),
        };
      });
      const label = width + "x" + height + ", places " + count;
      assert.deepEqual(result.bad, [], label);
      assert.deepEqual([result.cut, result.spill], [[], 0], label);
      assert.equal(result.controls, 3 + count, label);
      assert.equal(result.overflow, false, label);
      assert.ok(result.margin >= height * .09 && result.font >= 16, label + " " + JSON.stringify(result));
      if (shots && [800, 1280, 1440].includes(width) && [2, 6].includes(count)) {
        await page.screenshot({ path: join(shots, width + "-" + height + "-" + count + ".png") });
      }
    }
  }
  console.log(sizes.length * 4, "layouts passed including hit targets, readable search and bottom clearance");
  await page.setViewportSize({width:800,height:340});
  await page.click("#cs");
  await page.locator("#q").fill("moon & sky");
  await page.setViewportSize({width:800,height:210});
  assert.ok(await page.evaluate(() => document.activeElement.id === "q" && document.activeElement.getBoundingClientRect().bottom < innerHeight));
  assert.equal(await page.inputValue("#q"), "moon & sky");
  await page.setViewportSize({width:800,height:340});
  const check = async (action, url) => {
    await action();
    await page.waitForURL(url, {timeout:4000});
    await page.goBack();
    await page.waitForSelector("#stage:not(.entering)");
  };
  await check(() => page.press("#q", "Enter"), "https://portal.bitblocks.network/walk/cyberspace/#q=moon%20%26%20sky");
  await page.fill("#q", "test.example");
  await check(() => page.click("#cs"), "https://test.example/");
  await page.fill("#q", "");
  await check(() => page.click("#door"), "https://portal.bitblocks.network/walk/cyberspace/");
  await check(() => page.locator(".place").last().click(), "https://city.example/");
  await page.goto(base + "?7");
  await check(() => page.click("#door"), "https://room.example/");
  await page.fill("#q", "moon");
  await check(() => page.click("#cs"), "https://search.example/?q=moon");
  assert.deepEqual(errors, []);
  console.log("Focus, input, Search, Enter, address, door, shortcuts, custom settings and Back passed.");
} finally {
  await browser.close();
}
