package android.content;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class Context {
    private boolean mAllowPermission = true;

    public void setAllowPermissionForTest(boolean allow) {
        mAllowPermission = allow;
    }

    public void enforceCallingOrSelfPermission(String permission, String message) {
        if (!mAllowPermission) {
            throw new SecurityException(message);
        }
    }
}
