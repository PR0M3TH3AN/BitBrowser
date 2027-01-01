#include <cassert>
#include <iostream>
#include <functional>
#include <memory>
#include <queue>
#include <string>
#include "wolvic/browser/vr/wvr_overlap.h"
using namespace wolvic;
using std::make_unique;

#define DCHECK assert
#define TRACE_EVENT_INSTANT(...) ((void)0)
#define LOG(...) std::cerr
enum Scenario {baseline, early, failed_create, failed_export, invalid_clone, no_context, no_surface, unbound, retry, plain, count};
Scenario scenario;
bool kBitBrowserOverlapEarlyFence=true;
std::string events;
int sent, swaps, attempts, ticks, sent_at;
bool current;
namespace base {
template<class T>using FunctionRef=std::function<T>;
struct FeatureList {static bool IsEnabled(bool){return scenario!=baseline;}};
struct TimeTicks {
 static TimeTicks Now(){return {};}
 TimeTicks operator+(int)const{return {};}
};
int Microseconds(uint64_t){return 0;}
int DoNothing(){return 0;}
}
namespace gfx {
struct Handle {
 bool valid=true;
 bool is_null(){return !valid;}
 Handle Clone()const{return {scenario!=invalid_clone || attempts>1};}
};
struct GpuFence{Handle GetGpuFenceHandle(){return {};}};
struct FrameData{};
}
namespace gl {
struct GLFence {
 static std::unique_ptr<GLFence> CreateForGpuFence(){
  ++attempts;
  if(scenario==failed_create&&attempts==1)return {};
  return make_unique<GLFence>();
 }
 std::unique_ptr<gfx::GpuFence> GetGpuFence(){
  if(scenario==failed_export&&attempts==1)return {};
  return make_unique<gfx::GpuFence>();
 }
};
struct NativeViewGLSurfaceEGL{
 void SetPresentationTimestamp(base::TimeTicks){events+='T';}
 void SwapBuffers(int,gfx::FrameData){
  ++swaps;events+='S';ticks+=8000; // fixed synthetic Android queue stall
 }
};
}
struct Context{
 bool IsCurrent(void*){return current;}
 bool MakeCurrent(gl::NativeViewGLSurfaceEGL*){current=true;return true;}
};
namespace device {
struct WebXrSharedBuffer{
 struct Tex{int target=0,id=0;}local_texture;
 struct Image{bool is_valid(){return true;}}local_eglimage;
};
struct WebXrFrame{
 bool state_locked=true;
 std::unique_ptr<WebXrSharedBuffer> shared_buffer=make_unique<WebXrSharedBuffer>();
};
}
using GLfloat=float;
using GLint=int;
enum{GL_TEXTURE0,GL_FLOAT,GL_FALSE,GL_TRIANGLES,GL_COLOR_BUFFER_BIT};
void glViewport(int,int,int,int){}
void glClear(int){}
void glUseProgram(int){}
void glActiveTexture(int){}
void glBindTexture(int,int){}
int glGetUniformLocation(int,const char*){return 0;}
void glUniform1i(int,int){}
int glGetAttribLocation(int,const char*){return 0;}
void glVertexAttribPointer(int,int,int,int,int,const float*){}
void glEnableVertexAttribArray(int){}
void glDisableVertexAttribArray(int){}
void glDrawArrays(int,int,int){events+='R';if(scenario==no_context)current=false;}
struct WvrGraphicsDelegate{
 bool marked_=false;
 int blit_program_=1;
 std::unique_ptr<Context> context_=make_unique<Context>();
 using Surface=gl::NativeViewGLSurfaceEGL;
 std::unique_ptr<Surface> surface_=make_unique<Surface>(), webxr_surface_texture_surface_=make_unique<Surface>();
 struct Size{int width(){return 1;}int height(){return 1;}}webxr_surface_size_;
 int webxr_surface_size(){return 1;}
 int webxr_texture_handle(){return 1;}
 void CreateBlitProgram(){}
 void ServerWaitForGpuFence(std::unique_ptr<gfx::GpuFence> f){assert(f);events+='W';}
 std::unique_ptr<gfx::GpuFence> CreateGpuFence(bool keep_surface=false);
 bool BlitSharedBufferToSurfaceTexture(device::WebXrSharedBuffer*,uint64_t=0,bool=false,base::FunctionRef<void()> = +[] {});
};
struct WvrFrameSteps{enum class Mark{kCopied,kOffered}; static void OverlappedPassed(Mark,uint64_t){}};
struct Client{
 void OnSubmitFrameGpuFence(gfx::Handle h){assert(h.valid);assert(++sent==1);events+='F';sent_at=ticks;}
};
struct WvrManager{
 int blend_mode_=0,session_type_=0;
 std::unique_ptr<WvrOverlap> overlap_=make_unique<WvrOverlap>();
 std::unique_ptr<gfx::GpuFence> overlap_fence_=make_unique<gfx::GpuFence>();
 std::unique_ptr<WvrGraphicsDelegate> graphics_=make_unique<WvrGraphicsDelegate>();
 std::unique_ptr<Client>submit_client_=make_unique<Client>();
 struct API{
  struct State{bool copyTrial=false;};
  State get_system_state(){return {};}
  void OverlapOffer(uint64_t,int,int,int,int,uint64_t){assert(swaps==1);events+='O';}
 } api, *wvr_api_=&api;
 struct Web{
  device::WebXrFrame f;
  device::WebXrFrame*GetProcessingFrame(){return &f;}
  bool HaveRenderingFrame(){return false;}
  void EndFrameRendering(){}
  void TransitionFrameProcessingToRendering(){assert(!f.state_locked);events+='P';}
  void TryDeferredProcessing(){events+='D';}
 }webxr_;
 void AskOverlapped(){events+='A';}
 std::queue<int>pending_frames_;
 struct Pending{operator bool() const{return false;} void Run(){assert(false);}}pending_getframedata_;
 void CopyOverlapped();
 void DrawFrameSubmitNow(device::WebXrFrame* processing_frame,bool fence_sent=false);
};
#include "methods.h"
int main(){
 for(int i=0;i<count;++i){
  scenario=Scenario(i);sent=swaps=attempts=ticks=0;sent_at=-1;events.clear();current=true;
  WvrManager w;
  if(scenario==plain){
   auto& g=*w.graphics_;g.ServerWaitForGpuFence(std::move(w.overlap_fence_));
   auto frame=w.webxr_.GetProcessingFrame();
   assert(g.BlitSharedBufferToSurfaceTexture(frame->shared_buffer.get(),0,false));
   frame->state_locked=false;
   w.DrawFrameSubmitNow(frame);
   assert(events=="WRSFP");
  }else{
   auto& o=*w.overlap_;
   if(scenario==no_surface)w.graphics_->webxr_surface_texture_surface_.reset();
   if(scenario==unbound)w.submit_client_.reset();
   if(scenario==retry){o.Start();o.Submitted();o.Drawn();assert(o.Copied()==1);}
   o.Start();o.Submitted();w.pending_frames_.push(1);
   w.CopyOverlapped();assert(events.empty()); // no producer fence yet
   o.Drawn();
   if(scenario==retry){
    w.CopyOverlapped();assert(events.empty()); // preceding offer not fetched
    assert(o.Fetched(1));
   }
   w.CopyOverlapped();w.CopyOverlapped();
   assert(w.pending_frames_.empty());
   if(scenario==early||scenario==retry)assert(events=="WRFTSOPD"&&attempts==1&&sent_at==0);
   else if(scenario==no_surface)assert(events=="WAFPD"&&swaps==0&&attempts==1);
   else if(scenario==unbound)assert(events=="WRTSOPD"&&attempts==0);
   else assert(events=="WRTSOFPD"&&sent_at==8000);
   if(scenario==failed_create||scenario==failed_export||scenario==invalid_clone)assert(attempts==2);
   if(scenario==no_context||scenario==baseline)assert(attempts==1);
  }
  std::cout<<"case "<<i<<" "<<events<<" send_us="<<sent_at<<" swap_end_us="<<ticks<<"\n";
 }
}
