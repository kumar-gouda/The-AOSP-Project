package android.os;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class HandlerThread {
    private final String mName;
    private Looper mLooper;

    public HandlerThread(String name) {
        mName = name;
    }

    public synchronized void start() {
        if (mLooper == null) {
            mLooper = new Looper(mName);
        }
    }

    public synchronized Looper getLooper() {
        return mLooper;
    }

    public synchronized boolean quitSafely() {
        if (mLooper != null) {
            mLooper.quitSafely();
            return true;
        }
        return false;
    }
}
