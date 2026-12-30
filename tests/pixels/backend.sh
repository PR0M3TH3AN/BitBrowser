#!/bin/sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: backend.sh PATCHED_CHROMIUM_SRC PATCHED_WOLVIC}
shell=${2:?supply patched Wolvic}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
j=$shell/app/src/common
# Host Android stand-ins observe order and force a real failure branch.
cat > "$out/ErrnoException.java" <<'JAVA'
package android.system;
public class ErrnoException extends Exception {}
JAVA
cat > "$out/OsConstants.java" <<'JAVA'
package android.system;
public final class OsConstants { public static final int O_RDONLY = 0; }
JAVA
cat > "$out/Os.java" <<'JAVA'
package android.system;
import java.io.File;
import java.io.FileDescriptor;
public final class Os {
    public static File expected;
    public static boolean failSync;
    public static int syncs, closes;
    private static FileDescriptor current;
    public static FileDescriptor open(String path, int flags, int mode) throws ErrnoException {
        assert new File(path).equals(expected) && flags == OsConstants.O_RDONLY;
        assert !new File(expected, "try-angle-vulkan-once").exists();
        assert current == null;
        return current = new FileDescriptor();
    }
    public static void fsync(FileDescriptor fd) throws ErrnoException {
        assert fd != null && fd == current;
        syncs++;
        if (failSync) throw new ErrnoException();
    }
    public static void close(FileDescriptor fd) throws ErrnoException {
        assert fd != null && fd == current;
        current = null;
        closes++;
    }
}
JAVA
${JAVA_HOME:+$JAVA_HOME/bin/}javac -d "$out" "$out/ErrnoException.java" "$out/OsConstants.java" "$out/Os.java" "$j/shared/com/igalia/wolvic/utils/BitBrowserVulkan.java" "$here/VulkanTest.java"
# Death after arming but before starting leaves the request pending. Death
# immediately after consumption cannot arm a second experimental startup.
for step in arm consume normal; do
    if [ "$step" = normal ]; then set --; else set -- "$step"; fi
    ${JAVA_HOME:+$JAVA_HOME/bin/}java -ea -cp "$out" VulkanTest "$out" "$@"
done
python3 - "$j" <<'PY'
import pathlib, sys, xml.etree.ElementTree as ET
j = pathlib.Path(sys.argv[1])
r = (j / 'chromium/com/igalia/wolvic/browser/api/impl/RuntimeImpl.java').read_text()
assert r.index('CommandLine.init(') < r.index('BitBrowserVulkan.take(') < r.index('"use-gl", "angle"') < r.index('"use-angle", "vulkan"') < r.index('LibraryLoader.getInstance().ensureInitialized()')
res = j.parent / 'main/res'
layout = ET.parse(res/'layout/options_developer.xml')
key = '{http://schemas.android.com/apk/res/android}id'
groups = [[child.get(key) for child in parent] for parent in layout.iter()]
expected = ['@+id/overlap_frames_switch', '@+id/bitbrowser_overlap_note', '@+id/vulkan_worlds_switch']
assert any(group[i:i+3] == expected for group in groups for i in range(len(group))), 'Overlap note separated from its switch'
assert ET.parse(res/'values/strings.xml').find('./string[@name="bitbrowser_vulkan_worlds"]') is not None
PY
{
  echo '#include <string>'
  echo '#include <cassert>'
  sed -n '/^inline std::string GpuBackendPath(/,/^}/p; /^inline std::string GpuBackendFamily(/,/^}/p' "$src/wolvic/bitbrowser/nswp_gpu_time.h"
  cat <<'CPP'
int main() {
  assert(GpuBackendPath("", "").empty());
  assert(GpuBackendPath("ANGLE (Qualcomm, Adreno, OpenGL ES 3.2)", "") == "angle-gles");
  assert(GpuBackendPath("ANGLE (Qualcomm, Vulkan 1.3)", "") == "angle-vulkan");
  assert(GpuBackendPath("ANGLE (Google, Vulkan SwiftShader)", "") == "software");
  assert(GpuBackendPath("Adreno", "OpenGL ES 3.2") == "native-gles");
  assert(GpuBackendPath("ANGLE (unknown)", "OpenGL ES 3.2") == "other");
  assert(GpuBackendFamily("angle-vulkan") == "vulkan");
  assert(GpuBackendFamily("native-gles") == "opengles");
  assert(GpuBackendFamily("angle-gles") == "opengles");
  assert(GpuBackendFamily("software") == "other");
}
CPP
} > "$out/test.cc"
${CXX:-g++} -std=c++20 -Wall -Wextra -Werror "$out/test.cc" -o "$out/test"
"$out/test"
echo 'PASS Vulkan one-shot, wiring and backend recognition'
