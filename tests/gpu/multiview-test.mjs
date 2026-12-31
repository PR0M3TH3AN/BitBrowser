import assert from 'node:assert/strict';
import {stereoLayout,multiviewTrial} from './multiview.mjs';
const left={eye:'left',v:{x:0,y:0,width:128,height:96}};
const right={eye:'right',v:{x:128,y:0,width:128,height:96}};
const layer={framebufferWidth:256,framebufferHeight:96,getViewport:x=>x.v};
assert.equal(stereoLayout(layer,[right,left])[0],left);
for(const views of [[left],[left,left],[left,{...right,v:{...right.v,x:120}}],[left,{...right,v:{...right.v,width:64}}]])
  assert.throws(()=>stereoLayout(layer,views));
assert.throws(()=>multiviewTrial({getExtension:()=>null},layer),/OVR_multiview2/);
assert.throws(()=>multiviewTrial({getExtension:()=>({}),getParameter:()=>1},layer),/two views/);
console.log('PASS unsupported multiview, missing eye, uneven, overlapping and reversed viewports');
const ext={getExtension:()=>({}),getParameter:()=>2};
assert.throws(()=>multiviewTrial(ext,{...layer,antialias:true}),/Unsupported target/);
assert.throws(()=>multiviewTrial(ext,{...layer,ignoreDepthValues:false}),/Unsupported target/);
