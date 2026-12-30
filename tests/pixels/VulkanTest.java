import com.igalia.wolvic.utils.BitBrowserVulkan;
import java.io.File;

class VulkanTest {
    public static void main(String[] args) {
        File dir = new File(args[0]);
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
        assert !BitBrowserVulkan.arm(new File(dir, "missing"), true);
        assert BitBrowserVulkan.arm(dir, true);
        assert BitBrowserVulkan.armed(dir);
        assert BitBrowserVulkan.arm(dir, false);
        assert !BitBrowserVulkan.take(dir);
        assert BitBrowserVulkan.arm(dir, true);
        assert BitBrowserVulkan.take(dir);
        // Simulate the very next start after crashing before any success callback.
        assert !BitBrowserVulkan.take(dir);
        assert !BitBrowserVulkan.armed(dir);
    }
}
