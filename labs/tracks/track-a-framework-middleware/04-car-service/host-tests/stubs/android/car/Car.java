package android.car;

import android.content.Context;
import android.os.Handler;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class Car {
    public static final String PROPERTY_SERVICE = "property";
    public static final long CAR_WAIT_TIMEOUT_DO_NOT_WAIT = 0L;

    public interface CarServiceLifecycleListener {
        void onLifecycleChanged(Car car, boolean ready);
    }

    public interface Factory {
        Car create(Context context, Handler handler, long waitTimeoutMs,
                CarServiceLifecycleListener listener);
    }

    private static volatile Factory sFactory = null;

    public static void setFactoryForTest(Factory factory) {
        sFactory = factory;
    }

    public static Car createCar(Context context, Handler handler, long waitTimeoutMs,
            CarServiceLifecycleListener listener) {
        Factory f = sFactory;
        if (f != null) {
            return f.create(context, handler, waitTimeoutMs, listener);
        }
        return new Car();
    }

    public Object getCarManager(String serviceName) {
        return null;
    }

    public void disconnect() {}
}
