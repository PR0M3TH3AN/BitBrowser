package org.chromium.wolvic;

import android.graphics.SurfaceTexture;

public class AcquireTest {
    static WVRSurfaceTexture make(long id, SurfaceTexture surface) {
        try {
            var factory = WVRSurfaceTexture.class.getDeclaredMethod("create", long.class, SurfaceTexture.class);
            factory.setAccessible(true);
            return (WVRSurfaceTexture) factory.invoke(null, id, surface);
        } catch (ReflectiveOperationException e) {
            throw new AssertionError(e);
        }
    }

    public static void main(String[] args) {
        SurfaceTexture first = new SurfaceTexture();
        var a = make(1, first);
        assert !a.acquireFreshFrame();
        first.next = 500;
        assert a.acquireFreshFrame();
        assert !a.acquireFreshFrame();
        first.next = 510;
        first.failure = true;
        assert !a.acquireFreshFrame();
        first.failure = false;
        // B01 late source after teardown, including numeric handle reuse.
        SurfaceTexture second = new SurfaceTexture();
        var b = make(1, second);
        assert !a.acquireFreshFrame();
        a.release();
        assert WVRSurfaceTexture.lookup(1) == b;
        second.next = 1;
        assert b.acquireFreshFrame(); // unrelated local clock
        // B02 superseded during the actual acquire.
        second.next = 2;
        second.redirect = () -> make(2, new SurfaceTexture());
        assert !b.acquireFreshFrame();
        b.release();
        var c = WVRSurfaceTexture.lookup(2);
        c.release();
        assert !c.acquireFreshFrame();
        System.out.println("WVRSurfaceTexture tests passed");
    }
}
