// Run with a local Playwright and IWER. No device or privileged browser flags.
import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {createServer} from 'node:http';
import {createRequire} from 'node:module';
import {once} from 'node:events';
import {rendererHint,timing} from './stats.mjs';
const require=createRequire(import.meta.url);
const {chromium}=require('playwright');
const iwer=await readFile(process.env.IWER_JS,'utf8');
assert.equal(rendererHint('ANGLE (Qualcomm, Adreno)'), 'Adreno reported');
assert.equal(rendererHint('ANGLE (SwiftShader Device)'), 'software reported');
assert.equal(rendererHint('WebKit WebGL'), 'other or masked');
assert.equal(timing([14,28,14],72).estimatedMissed,1);
assert.equal(timing([14,28],null).estimatedMissed,null);
assert.equal(timing([]),null);
const files={'/':['index.html','text/html'],'/check.js':['check.js','text/javascript'],'/stats.mjs':['stats.mjs','text/javascript']};
const srv=createServer(async(req,res)=>{
  const file=Object.hasOwn(files,req.url) && files[req.url];
  if (!file) { res.writeHead(404); res.end(); return; }
  res.writeHead(200,{'Content-Type':file[1]});
  res.end(await readFile(new URL(file[0],import.meta.url)));
});
srv.listen(0,'127.0.0.1');
await once(srv,'listening');
let browser;
try {
  browser=await chromium.launch({executablePath:process.env.CHROME});
  const page=await browser.newPage({viewport:{width:390,height:840}});
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  const url='http://127.0.0.1:'+srv.address().port;
  const result=async()=>JSON.parse(await page.inputValue('#report'));
  await page.addInitScript({content:iwer+`
    ;const dev=new IWER.XRDevice(IWER.metaQuest3,{stereoEnabled:true});
    dev.installRuntime({forceInstall:true});
    const enter=navigator.xr.requestSession.bind(navigator.xr);
    navigator.xr.requestSession=async (...args)=>{
      if(window.rejectTrial)throw new DOMException('Skipped','NotAllowedError');
      const session=await enter(...args);
      const raf=session.requestAnimationFrame.bind(session);
      let n=0;
      session.requestAnimationFrame=cb=>raf((_,frame)=>cb(200*n++,frame));
      return session;
    };`});
  await page.goto(url);
  await page.click('#check');
  await page.waitForSelector('#start:enabled',{timeout:12000});
  console.log('Desktop test only',await page.innerText('#caps'));
  assert.equal(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),true);
  assert.equal((await result()).webgl.antialias,false);
  if(process.env.SCREENSHOT)await page.screenshot({path:process.env.SCREENSHOT,fullPage:true});
  for (const mode of ['base','crop','draws','pixels']) {
    await page.selectOption('#mode',mode);
    await page.click('#start');
    await page.waitForSelector('#start:enabled',{timeout:30000});
    const t=(await result()).trials.at(-1);
    console.log(mode,t.completed,t.error ?? '',t.cadence?.samples,t.first?.length);
    assert.ok(t.completed,JSON.stringify(t));
    assert.equal(t.first.length,2);
    assert.ok(t.cadence.samples>=45);
    if(mode==='crop')assert.equal(t.scaled.length,2);
  }
  await page.evaluate(()=>{window.rejectTrial=true;});
  await page.click('#start');
  await page.waitForSelector('#start:enabled');
  assert.equal((await result()).trials.at(-1).error,'NotAllowedError');
  await page.evaluate(()=>Object.defineProperty(navigator,'gpu',{value:undefined}));
  await page.click('#check');
  await page.waitForSelector('#start:enabled');
  assert.equal((await result()).webgpu.state,'API unavailable');
  assert.deepEqual(errors,[]);
  console.log('PASS emulated graphics routes. Timestamps were synthetic.');
} finally {
  await browser?.close();
  srv.close();
}
