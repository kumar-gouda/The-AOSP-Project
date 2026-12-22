package android.os;

import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.RejectedExecutionException;
import java.util.concurrent.ScheduledFuture;
import java.util.concurrent.TimeUnit;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class Handler {
    private final Looper mLooper;
    private final Map<Runnable, ScheduledFuture<?>> mPending = new ConcurrentHashMap<>();

    public Handler(Looper looper) {
        mLooper = looper;
    }

    public boolean post(Runnable r) {
        return postDelayed(r, 0L);
    }

    public boolean postDelayed(Runnable r, long delayMillis) {
        try {
            ScheduledFuture<?> future = mLooper.executor.schedule(() -> {
                mPending.remove(r);
                r.run();
            }, Math.max(0L, delayMillis), TimeUnit.MILLISECONDS);
            mPending.put(r, future);
            return true;
        } catch (RejectedExecutionException ignored) {
            return false;
        }
    }

    public void removeCallbacks(Runnable r) {
        ScheduledFuture<?> future = mPending.remove(r);
        if (future != null) {
            future.cancel(false);
        }
    }
}
