// Run with a local Playwright installation. No server or network needed.
const { chromium } = require('playwright');
const fs = require('node:fs/promises');
const assert = require('node:assert/strict');
const path = require('node:path');

(async () => {
  const browser = await chromium.launch();
  try {
    const page = await browser.newPage({ acceptDownloads: true, serviceWorkers: 'block' });
    const html = await fs.readFile(path.join(__dirname, 'index.html'), 'utf8');
    const origin = 'https://download.test/';
    await page.route('**/*', route => route.request().url() === origin
      ? route.fulfill({ contentType: 'text/html; charset=utf-8', body: html })
      : route.abort());
    await page.goto(origin);
    const samples = JSON.parse(await page.locator('#samples').textContent());
    assert.equal(samples.length, 3);
    for (const [name, , encoded] of samples) {
      const [download] = await Promise.all([
        page.waitForEvent('download', {timeout: 5000}),
        page.getByRole('button', { name, exact: true }).click()
      ]);
      assert.equal(download.suggestedFilename(), name);
      const actual = await fs.readFile(await download.path());
      assert.ok(actual.equals(Buffer.from(encoded, 'base64')), 'Saved bytes changed');
      console.log('Desktop fixture passed', name, actual.length, 'bytes');
    }
  } finally {
    await browser.close();
  }
})().catch(error => {console.error(error); process.exitCode = 1;});
