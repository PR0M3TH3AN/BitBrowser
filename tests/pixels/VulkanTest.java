import com.igalia.wolvic.utils.BitBrowserVulkan;
import java.io.File;
import android.system.Os;

class VulkanTest {
    public static void main(String[] args) {
        File dir = new File(args[0]);
        Os.expected = dir;
        if (args.length == 2) {
            if (args[1].equals("arm")) {
                assert BitBrowserVulkan.arm(dir, true);
            } else {
                assert args[1].equals("consume");
                assert BitBrowserVulkan.take(dir);
                assert !BitBrowserVulkan.armed(dir);
            }
            // End this test process without shutdown hooks or an app callback.
            Runtime.getRuntime().halt(0);
        }
        assert !BitBrowserVulkan.take(dir);
        assert !BitBrowserVulkan.take(null);
        assert Os.syncs == 0;
        assert BitBrowserVulkan.arm(dir, true);
        Os.failSync = true;
        assert !BitBrowserVulkan.take(dir) : "a failed directory fsync must select normal startup";
        assert Os.syncs == 1 && Os.closes == 1;
        assert !BitBrowserVulkan.armed(dir);
        Os.failSync = false;
        assert !BitBrowserVulkan.arm(new File(dir, "missing"), true);
        assert BitBrowserVulkan.arm(dir, true);
        assert BitBrowserVulkan.armed(dir);
        assert BitBrowserVulkan.arm(dir, false);
        assert !BitBrowserVulkan.take(dir);
        assert BitBrowserVulkan.arm(dir, true);
        assert BitBrowserVulkan.take(dir);
        assert Os.syncs == 2 && Os.closes == 2;
        // Simulate the very next start after crashing before any success callback.
        assert !BitBrowserVulkan.take(dir);
        assert !BitBrowserVulkan.armed(dir);
    }
}
