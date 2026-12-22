package android.util;

import java.util.ArrayList;
import java.util.List;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class Slog {
    private static final List<String> ERRORS = new ArrayList<>();

    public static synchronized void clearForTest() {
        ERRORS.clear();
    }

    public static synchronized List<String> getErrorsForTest() {
        return new ArrayList<>(ERRORS);
    }

    public static int i(String tag, String msg) {
        return 0;
    }

    public static int w(String tag, String msg) {
        return 0;
    }

    public static int w(String tag, String msg, Throwable tr) {
        return 0;
    }

    public static synchronized int e(String tag, String msg) {
        ERRORS.add(tag + ": " + msg);
        return 0;
    }

    public static synchronized int e(String tag, String msg, Throwable tr) {
        ERRORS.add(tag + ": " + msg + " (" + tr + ")");
        return 0;
    }
}
