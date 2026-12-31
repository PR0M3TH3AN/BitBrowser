// A real OVR two-layer draw. The extra read to present both layers to a
// side-by-side XRWebGLLayer counts against multiview. No change to the shell.
import {timing} from './stats.mjs';

export function stereoLayout(layer, views) {
  const eyes=[views.find(v=>v.eye==='left'),views.find(v=>v.eye==='right')];
  const w=layer.framebufferWidth/2,h=layer.framebufferHeight;
  if(views.length!==2 || !Number.isInteger(w) || w<1 || h<1 || eyes.some((eye,i)=>{
    const v=eye&&layer.getViewport(eye);
    return !v || v.width!==w || v.height!==h || v.x!==i*w || v.y!==0;
  })) throw Error('Need two full, equal side-by-side viewports');
  return eyes;
}

function link(gl,vertex,fragment) {
  const p=gl.createProgram();
  try {
    for(const [type,src] of [[gl.VERTEX_SHADER,vertex],[gl.FRAGMENT_SHADER,fragment]]) {
      const shader=gl.createShader(type);
      gl.attachShader(p,shader);
      gl.deleteShader(shader);
      gl.shaderSource(shader,src);
      gl.compileShader(shader);
      if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
    }
    gl.linkProgram(p);
    if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));
    return p;
  } catch(e) { gl.deleteProgram(p);throw e; }
}

// A fixed ridgeline and a grid underfoot reveal eye swaps, seams and bad
// poses. Equal work in the two vertex shaders, except for eye selection.
const rows=128,columns=256;
function vertex(multi) {
  return `#version 300 es
${multi?'#extension GL_OVR_multiview2 : require\nlayout(num_views=2) in;':'uniform int eye;'}
uniform mat4 projection[2], view[2];
uniform int row;
out vec3 world;
float hills(vec2 p){
  float r=abs(p.x-1.4*sin(p.y*.32))*.24;
  float rough=sin(p.x*.85+p.y*.3)+sin(p.y*.91-p.x*.51)*.55+sin(p.x*2.3-p.y*1.75)*.12;
  return -1.65+smoothstep(.32,1.1,r)*(r*1.35+.7*rough)+.028*rough;
}
void main(){
  int i=${multi?'int(gl_ViewID_OVR)':'eye'};
  vec2 p=vec2(float(gl_VertexID/2)/${columns}.0-.5,float(row+(gl_VertexID&1))/${rows}.0-.75)*vec2(32.,48.);
  world=vec3(p.x,hills(p),p.y);
  gl_Position=projection[i]*view[i]*vec4(world,1.);
}`;
}
const fragment=`#version 300 es
precision highp float;
in vec3 world;
out vec4 color;
void main(){
  vec3 n=normalize(cross(dFdx(world),dFdy(world)));
  float sun=max(0.,dot(n,normalize(vec3(.66,.47,-.35))));
  float rock=smoothstep(.18,.8,1.-n.y);
  float strata=sin(28.*world.y+sin(2.*world.x+world.z));
  vec3 c=mix(vec3(.26,.4,.33),vec3(.69,.39,.22)+.06*strata,rock);
  vec2 width=max(fwidth(world.xz),vec2(.0001));
  vec2 dist=abs(fract(world.xz+.5)-.5)/width;
  c+=.12*(1.-smoothstep(.18,1.1,min(dist.x,dist.y)))*(1.-rock);
  c*=vec3(.5,.54,.69)+sun*vec3(1.05,.87,.65);
  color=vec4(mix(c,vec3(.93,.78,.64),smoothstep(4.,36.,length(world))),1.);
}`;

export function multiviewTrial(gl, layer) {
  const ext=gl.getExtension('OVR_multiview2');
  if(!ext)throw Error('OVR_multiview2 unavailable');
  if(!(gl.getParameter(ext.MAX_VIEWS_OVR)>=2))throw Error('Need two views');
  const w=layer.framebufferWidth/2,h=layer.framebufferHeight;
  if(!Number.isInteger(w)||w<=0||h<=0||layer.antialias||layer.ignoreDepthValues===false)throw Error('Unsupported target');
  const cleanup=[];
  function own(resource,free) {
    if(!resource)throw Error('GPU allocation failed');
    cleanup.push(()=>free.call(gl,resource));
    return resource;
  }
  function dispose(){
    gl.useProgram(null);
    gl.disable(gl.DEPTH_TEST);
    gl.bindFramebuffer(gl.FRAMEBUFFER,null);
    gl.bindTexture(gl.TEXTURE_2D_ARRAY,null);
    while(cleanup.length)cleanup.pop()();
  }
  try {
    const target=own(gl.createFramebuffer(),gl.deleteFramebuffer);
    gl.bindFramebuffer(gl.FRAMEBUFFER,target);
    const attach=(slot,format)=>{
      const t=own(gl.createTexture(),gl.deleteTexture);
      gl.bindTexture(gl.TEXTURE_2D_ARRAY,t);
      gl.texStorage3D(gl.TEXTURE_2D_ARRAY,1,format,w,h,2);
      for(const p of [gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])
        gl.texParameteri(gl.TEXTURE_2D_ARRAY,p,gl.NEAREST);
      ext.framebufferTextureMultiviewOVR(gl.FRAMEBUFFER,slot,t,0,0,2);
      return t;
    };
    const color=attach(gl.COLOR_ATTACHMENT0,gl.RGBA8);
    attach(gl.DEPTH_ATTACHMENT,gl.DEPTH_COMPONENT24);
    if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)throw Error('Incomplete multiview target');
    const pipelines=[false,true].map(multi=>{
      const p=own(link(gl,vertex(multi),fragment),gl.deleteProgram);
      const at=name=>gl.getUniformLocation(p,name);
      return {p,eye:at('eye'),row:at('row'),projection:at('projection[0]'),view:at('view[0]')};
    });
    const pack=own(link(gl,`#version 300 es
void main(){gl_Position=vec4(vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.,0.,1.);}`,
    `#version 300 es
precision highp float;
uniform highp sampler2DArray eyes;
out vec4 color;
void main(){
  ivec2 p=ivec2(gl_FragCoord.xy);
  color=texelFetch(eyes,ivec3(p.x%${w},p.y,p.x/${w}),0);
}`),gl.deleteProgram);
    if(gl.getError()!==gl.NO_ERROR)throw Error('Multiview setup failed');
    const proj=new Float32Array(32),view=new Float32Array(32);
    function draw(multi,views,present=true) {
      if(layer.framebufferWidth!==w*2||layer.framebufferHeight!==h)throw Error('Layer resized');
      const eyes=stereoLayout(layer,views);
      for(let i=0;i<2;i++){
        proj.set(eyes[i].projectionMatrix,16*i);
        view.set(eyes[i].transform.inverse.matrix,16*i);
      }
      gl.bindFramebuffer(gl.FRAMEBUFFER,multi?target:layer.framebuffer);
      gl.clearColor(.93,.78,.64,1);
      gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
      gl.enable(gl.DEPTH_TEST);
      const s=pipelines[+multi];
      gl.useProgram(s.p);
      gl.uniformMatrix4fv(s.projection,false,proj);
      gl.uniformMatrix4fv(s.view,false,view);
      for(let eye=0;eye<(multi?1:2);eye++){
        gl.viewport(eye*w,0,w,h);
        if(!multi)gl.uniform1i(s.eye,eye);
        for(let i=0;i<rows;i++){
          gl.uniform1i(s.row,i);
          gl.drawArrays(gl.TRIANGLE_STRIP,0,(columns+1)*2);
        }
      }
      gl.disable(gl.DEPTH_TEST);
      if(multi){
        // Only the offline timing control may stop at the layered target.
        if(!present)return;
        gl.bindFramebuffer(gl.FRAMEBUFFER,layer.framebuffer);
        gl.viewport(0,0,w*2,h);
        gl.useProgram(pack);
        gl.bindTexture(gl.TEXTURE_2D_ARRAY,color);
        gl.drawArrays(gl.TRIANGLES,0,3);
        gl.bindTexture(gl.TEXTURE_2D_ARRAY,null);
      }
    }
    return {draw,dispose,rows,color};
  } catch(e){dispose();throw e;}
}

export function comparison(gl,layer,hz) {
  const trial=multiviewTrial(gl,layer);
  const legs=[false,true,true,false].map(multi=>({multi,cpu:[],gaps:[]}));
  let previous,idx=-1;
  return {
    draw(ms,views,now){
      const next=Math.min(3,Math.floor(ms/4000)),leg=legs[next];
      if(next!==idx){
        idx=next;
        previous=undefined;
      }
      const sample=ms-next*4000>=1000;
      if(sample&&previous!==undefined&&now>previous)leg.gaps.push(now-previous);
      previous=now;
      // ANGLE rejects draws and clears on layered targets inside a
      // TIME_ELAPSED query. Keep both legs query-free for parity.
      const start=performance.now();
      trial.draw(leg.multi,views);
      if(sample)leg.cpu.push(performance.now()-start);
      if(ms<16000)return null;
      if(legs.some(l=>!l.gaps.length))throw Error('Missing leg');
      return legs.map(l=>({mode:l.multi?'OVR_multiview2':'separate',sceneDraws:l.multi?rows:rows*2,
        presentationDraws:+l.multi,cadence:timing(l.gaps,hz),cpuSubmit:timing(l.cpu),gpuDraw:null}));
    },
    dispose:trial.dispose
  };
}
