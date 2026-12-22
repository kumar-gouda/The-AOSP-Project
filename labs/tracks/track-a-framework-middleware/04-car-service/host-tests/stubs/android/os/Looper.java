package android.os;

import java.util.concurrent.ScheduledThreadPoolExecutor;

/** Host-only stub backed by a single-thread scheduler (not Android runtime code). */
public class Looper {
    final ScheduledThreadPoolExecutor executor;

    Looper(String name) {
        this.executor = new ScheduledThreadPoolExecutor(1, r -> {
            Thread t = new Thread(r, name);
            t.setDaemon(true);
            return t;
        });
        this.executor.setRemoveOnCancelPolicy(true);
    }

    void quitSafely() {
        executor.shutdown();
    }
}
