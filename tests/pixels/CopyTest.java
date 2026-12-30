package com.igalia.wolvic.utils;

import java.util.*;
import java.util.concurrent.*;

// Only substitute logcat, its clock and the Android activity. Exercise the
// real reader's lock, cancellation, single-owner rule and reply production.
class CopyTest {
    static final List<Boolean> edges = new CopyOnWriteArrayList<>();
    static final List<String> results = new CopyOnWriteArrayList<>();
    static final Semaphore release = new Semaphore(0);
    static final Semaphore finished = new Semaphore(0);
    static void collect(List<BitBrowserGpuTime.Reading> readings, long start)
            throws InterruptedException {
        release.acquire();
        for (int i = 1; i <= 4; ++i) {
            BitBrowserGpuTime.Reading r = new BitBrowserGpuTime.Reading();
            r.atMs = start + 1000L * i;
            r.gpuMs = 3000;
            r.gpuMHz = 640;
            readings.add(r);
        }
    }
    static void start(boolean trial, boolean clear) {
        BitBrowserGpuTime.start(5, trial ? edges::add : null, () -> clear, s -> {
            results.add(s == null ? "-" : s);
            finished.release();
        });
    }
    static String result() throws InterruptedException {
        if (!finished.tryAcquire(3, TimeUnit.SECONDS)) throw new AssertionError("no answer");
        return results.remove(0);
    }
    public static void main(String[] args) throws Exception {
        start(true, false);
        assert result().equals("-") && edges.isEmpty();
        start(false, true);
        release.release();
        assert result().contains("\"copyTrial\":false") && edges.isEmpty();
        start(true, true);
        start(true, true);
        assert result().equals("-") && edges.equals(List.of(true));
        BitBrowserGpuTime.worldCovered();
        assert edges.equals(List.of(true, false));
        release.release();
        assert result().equals("-");
        start(true, true);
        BitBrowserGpuTime.cancel();
        assert edges.equals(List.of(true, false, true, false));
        start(true, true);
        release.release();
        assert result().contains("\"copyTrial\":true");
        assert edges.equals(List.of(true, false, true, false, true, false));
        assert !BitBrowserGpuTime.isBusy() && results.isEmpty();
    }
}

class SpeedReports {
    static void pageMeasures() {}
}
@interface NonNull {}
@interface Nullable {}
