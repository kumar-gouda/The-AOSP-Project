package android.os;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class Binder {
    private static final ThreadLocal<Long> CALLING_IDENTITY = ThreadLocal.withInitial(() -> 1000L);

    public static long clearCallingIdentity() {
        long prev = CALLING_IDENTITY.get();
        CALLING_IDENTITY.set(0L);
        return prev;
    }

    public static void restoreCallingIdentity(long token) {
        CALLING_IDENTITY.set(token);
    }
}
