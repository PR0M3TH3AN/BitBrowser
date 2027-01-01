"""Check the paired sources after applying the private trial in scratch space."""
from pathlib import Path

engine = Path("engine/wolvic/browser/vr")
shell = Path("shell/app/src/main/cpp")
manager = (engine / "wvr_manager.cc").read_text()
world = (shell / "BrowserWorld.cpp").read_text()
blitter = (shell / "ExternalBlitter.cpp").read_text()
eyes = (shell / "DirectEyes.h").read_text()


def order(source, *needles):
    start = 0
    for needle in needles:
        start = source.index(needle, start) + len(needle)


assert (engine / "DirectPair.h").read_bytes() == (shell / "DirectPair.h").read_bytes()
assert "BASE_FEATURE(kBitBrowserDirectPair, base::FEATURE_DISABLED_BY_DEFAULT)" in manager
order(manager, "void WvrManager::CopyOverlapped()", "if (OfferDirect(processing_frame, number))",
      "return;", "ServerWaitForGpuFence(", "BlitSharedBufferToSurfaceTexture(")
offer = manager.split("bool WvrManager::OfferDirect(")[1].split("bool WvrManager::RetireDirect(")[0]
order(offer, "ImmersiveXRSessionType::VR", "VRDisplayBlendMode::Opaque", "state.overlapAllowed",
      "state.copyTrial", "navigationTransitionActive", "pair.Offer(", "OverlapOffer(number, 0")
assert "OnSubmitFrameGpuFence" not in offer and "state_locked = false" not in offer
order(manager, "bool WvrManager::RetireDirect(", "pair.Retire(", "Phase::Released",
      "handle.Adopt(", "handle.is_null()", "OnSubmitClientMojoConnectionError()",
      "OnSubmitFrameGpuFence(", "state_locked = false", "DrawFrameSubmitNow(frame, true)")
order(manager, "void WvrManager::ExitWebXRPresentation(", "CancelDirect();", "ExitWebXR();")
order(eyes, "slot.Claim(", "F_DUPFD_CLOEXEC", "AHardwareBuffer_acquire(",
      "EGL_SYNC_NATIVE_FENCE_FD_ANDROID", "wait_(display_", "Import(width, height)")
order(eyes, "void Finish(", "sync_(display_", "glFlush()", "export_(display_",
      "glFinish()", "Phase::Drained", "slot.Complete(", "close(fd)")
order(world, "bool\nBrowserWorld::TickOverlapped()", "if (direct)", "!m.immersivePanelHandle",
      "WebXRInterstialState::HIDDEN", "CarryFrame::Owner::Cover", "StartDirect(",
      "if (!direct) m.externalVR->SayFetched(said)", "m.frameEndHandler =",
      "FinishDirect(", "both && show", "SayFetched(number)", "m.device->EndFrame(")
order(blitter, "bool\nExternalBlitter::StartDirect(", "vr.StillPresentingFrame()",
      "m.direct.Start(", "vr.StillPresentingFrame()")
order(blitter, "void\nExternalBlitter::Draw(", "m.direct.Texture()", "glBindTexture(",
      "glDrawArrays(", "m.direct.Drawn(")
print("PASS protocol, handoff, fallback, release ordering and paired source checks")
