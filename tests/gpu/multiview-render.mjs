// Offline stereo parity test. Set SHOTS to retain PNGs, CHROME for a local binary.
import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import {mkdir,writeFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
const {chromium}=createRequire(import.meta.url)('playwright-core');
const browser=await chromium.launch({executablePath:process.env.CHROME,args:[
  '--host-resolver-rules=MAP * ~NOTFOUND','--disable-background-networking',
  '--enable-gpu','--use-angle='+(process.env.ANGLE||'gl')
]});
try {
  const page=await browser.newPage();
  await page.route('**/*',route=>{
    const url=new URL(route.request().url());
    if(url.origin!=='https://stereo.invalid')return route.abort();
    if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:'<!doctype html>'});
    if(!['/multiview.mjs','/stats.mjs'].includes(url.pathname))return route.abort();
    return route.fulfill({contentType:'text/javascript',path:fileURLToPath(new URL('.'+url.pathname,import.meta.url))});
  });
  await page.goto('https://stereo.invalid/');
  const {png,...result}=await page.evaluate(async timed=>{
    const {multiviewTrial}=await import('./multiview.mjs');
    const canvas=document.createElement('canvas'), w=timed?1260:640,h=timed?1320:640;
    canvas.width=2*w;canvas.height=h;
    const g=canvas.getContext('webgl2',{antialias:false,depth:true,preserveDrawingBuffer:true});
    const renderer=g.getParameter(g.getExtension('WEBGL_debug_renderer_info').UNMASKED_RENDERER_WEBGL);
    const layer={framebuffer:null,framebufferWidth:2*w,framebufferHeight:h,getViewport:v=>v.viewport,antialias:false};
    const eyes=['left','right'].map((eye,i)=>({eye,viewport:{x:i*w,y:0,width:w,height:h},
      projectionMatrix:new Float32Array([1.25,0,0,0,0,1.25,0,0,i?.025:-.025,0,-1.00125,-1,0,0,-.1000625,0]),
      transform:{inverse:{matrix:new Float32Array([1,0,0,0,0,1,0,0,0,0,1,0,i?-.032:.032,0,0,1])}}}));
    const trial=multiviewTrial(g,layer);
    const times=[];
    if(timed){
      const {timing}=await import('./stats.mjs');
      // ANGLE forbids TIME_ELAPSED around a layered draw. Drain a
      // batch with a one-pixel read. This includes submission, presentation
      // work and synchronization, and is never run in the headset.
      const pixel=new Uint8Array(4),count=8;
      // An offline lower bound. Drain the same two-layer target directly
      // without the side-by-side presentation step. Never claim display FPS.
      const probe=g.createFramebuffer();
      g.bindFramebuffer(g.FRAMEBUFFER,probe);
      g.framebufferTextureLayer(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,trial.color,0,1);
      if(g.checkFramebufferStatus(g.FRAMEBUFFER)!==g.FRAMEBUFFER_COMPLETE)throw Error('Cannot inspect array');
      for(const mode of ['separate','layers','packed','packed','layers','separate']){
        const cpu=[],wall=[];
        for(let i=0;i<18;i++){
          const start=performance.now();
          for(let k=0;k<count;k++){
            trial.draw(mode!=='separate',eyes,mode!=='layers');
            g.flush();
          }
          const end=performance.now();
          if(mode==='layers')g.bindFramebuffer(g.FRAMEBUFFER,probe);
          g.readPixels(0,0,1,1,g.RGBA,g.UNSIGNED_BYTE,pixel);
          const elapsed=performance.now()-start;
          if(g.getError())throw Error('GL error in batch');
          if(i>=6){cpu.push((end-start)/count);wall.push(elapsed/count);}
        }
        times.push({mode,submit:timing(cpu),wall:timing(wall)});
      }
      g.deleteFramebuffer(probe);
    }
    let draws=0;
    const draw=g.drawArrays.bind(g);
    g.drawArrays=(...a)=>{draws++;draw(...a);};
    function capture(multi) {
      draws=0;
      trial.draw(multi,eyes);
      const pixels=new Uint8Array(w*h*8);
      g.readPixels(0,0,2*w,h,g.RGBA,g.UNSIGNED_BYTE,pixels);
      if(g.getError())throw Error('GL error');
      return {draws,pixels,url:canvas.toDataURL()};
    }
    const a=capture(false),b=capture(true);
    eyes.reverse();
    const c=capture(true);
    trial.dispose();
    let maxDelta=0,aboveOne=0,changed=0,differentEyes=0,orderErrors=0;
    for(let p=0;p<a.pixels.length;p+=4) {
      let diff=0;
      for(let i=p;i<p+4;i++){
        diff=Math.max(diff,Math.abs(a.pixels[i]-b.pixels[i]));
        if(c.pixels[i]!==b.pixels[i])orderErrors++;
      }
      if(diff)changed++;
      if(diff>1)aboveOne++;
      maxDelta=Math.max(maxDelta,diff);
      if(p%(8*w)<4*w && b.pixels[p]!==b.pixels[p+4*w])differentEyes++;
    }
    return {renderer,w,h,times,draws:[a.draws,b.draws],pixels:w*h*2,maxDelta,aboveOne,changed,differentEyes,orderErrors,
      png:{separate:a.url,multiview:b.url}};
  },process.env.TIMED==='1');
  console.log(JSON.stringify(result,null,2));
  if(process.env.SHOTS){
    await mkdir(process.env.SHOTS,{recursive:true});
    for(const [key,url] of Object.entries(png))
      await writeFile(process.env.SHOTS+'/'+key+'.png',Buffer.from(url.split(',')[1],'base64'));
  }
  assert.deepEqual(result.draws,[256,129]);
  assert.ok(result.differentEyes>10000);
  assert.equal(result.orderErrors,0);
  assert.ok(result.aboveOne<result.pixels*.001);
} finally { await browser.close(); }
