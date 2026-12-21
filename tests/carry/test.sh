#!/bin/sh
# Host-only checks of paired patches. Arguments are patched source roots.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/CarryFrameTest.cpp" -o "$work/frame"
"$work/frame"
# Compile the actual WVRSurfaceTexture Java code with controlled buffer updates.
# The stubs model JNI annotations and a SurfaceTexture, never Android timing.
cat > "$work/SurfaceTexture.java" <<'STUB'
package android.graphics;
public class SurfaceTexture {
  public long stamp, next;
  public boolean failure;
  public Runnable redirect;
  public long getTimestamp() { return stamp; }
  public void updateTexImage() {
    if (failure) throw new IllegalStateException();
    if (redirect != null) redirect.run();
    stamp = next;
  }
  public void releaseTexImage() {}
  public void release() {}
  public void attachToGLContext(int name) {}
  public void detachFromGLContext() {}
}
STUB
cat > "$work/Log.java" <<'STUB'
package android.util;
public class Log { public static void w(String tag, String message, Throwable error) {} }
STUB
cat > "$work/LongSparseArray.java" <<'STUB'
package android.util;
public class LongSparseArray<T> extends java.util.HashMap<Long,T> {}
STUB
echo 'package org.jni_zero; public @interface CalledByNative {}' > "$work/CalledByNative.java"
echo 'package org.jni_zero; public @interface JNINamespace { String value(); }' > "$work/JNINamespace.java"
javac -d "$work" "$work"/*.java "$here/AcquireTest.java" "$2/wolvic/java/org/chromium/wolvic/WVRSurfaceTexture.java"
java -ea -cp "$work" org.chromium.wolvic.AcquireTest
