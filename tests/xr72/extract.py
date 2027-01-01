from pathlib import Path as P
import os
d=P("wolvic/browser/vr")
root=P(os.environ["WVRROOT"])
g=(d/"wvr_graphics_delegate.cc").read_text()
m=(d/"wvr_manager.cc").read_text()
def fn(source,name):
 start=source.index(name)
 return source[start:source.index('\n}',start)+2]+'\n'
# Compile the exact three WVR methods and the full GL blit against a fake
# cross-process queue. Only interfaces that need Chromium or Android are stubbed.
P("methods.h").write_text(
 fn(g,"std::unique_ptr<gfx::GpuFence> WvrGraphicsDelegate::CreateGpuFence(")+
 fn(g,"bool WvrGraphicsDelegate::BlitSharedBufferToSurfaceTexture(")+
 fn(m,"void WvrManager::DrawFrameSubmitNow(")+
 fn(m,"void WvrManager::CopyOverlapped("))
def ordered(source,*marks):
 pos=-1
 for mark in marks:
  pos=source.index(mark,pos+1)
# M150 receives a sync token directly. M158 consumes the export first.
token = ('processing_frame->shared_buffer->shared_image->EndExport('
         if 'export_result' in m else 'layer_updates[0]->sync_token')
ordered(m, token, 'mailbox_bridge_->WaitSyncToken(', 'mailbox_bridge_->CreateGpuFence(')
ordered(m,'void WvrManager::OnWebXrTokenSignaled','overlap_fence_ = std::move(gpu_fence);','overlap_->Drawn();','CopyOverlapped();','graphics_->ServerWaitForGpuFence(','graphics_->BlitSharedBufferToSurfaceTexture(','DrawFrameSubmitNow(processing_frame);')
t=(root/'third_party/blink/renderer/platform/graphics/gpu/xr_frame_transport.cc').read_text()
ordered(t,'void XRFrameTransport::FramePreImage','WaitForGpuFenceReceived();','delegate->WaitOnFence(previous_frame_fence_.get());')
p=(root/'third_party/blink/renderer/modules/xr/xr_frame_provider.cc').read_text()
ordered(p,'void XRFrameProvider::SubmitFrame(', 'frame_transport_->FramePreImage(transport_delegate);','frame_transport_->FrameSubmit(')
