package android.os;

import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class ServiceManager {
    private static final Map<String, IBinder> SERVICES = new ConcurrentHashMap<>();

    public static void setServiceForTest(String name, IBinder binder) {
        if (binder == null) {
            SERVICES.remove(name);
        } else {
            SERVICES.put(name, binder);
        }
    }

    public static void clearForTest() {
        SERVICES.clear();
    }

    public static IBinder checkService(String name) {
        return SERVICES.get(name);
    }
}
