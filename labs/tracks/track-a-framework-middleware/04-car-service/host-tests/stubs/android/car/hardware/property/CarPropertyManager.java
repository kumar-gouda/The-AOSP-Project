package android.car.hardware.property;

import android.car.hardware.CarPropertyValue;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class CarPropertyManager {
    public static final float SENSOR_RATE_ONCHANGE = 0.0f;

    public interface CarPropertyEventCallback {
        void onChangeEvent(CarPropertyValue value);
        void onErrorEvent(int propId, int zone);
    }

    public boolean registerCallback(CarPropertyEventCallback callback, int propertyId, float rate) {
        return true;
    }

    public void unregisterCallback(CarPropertyEventCallback callback) {}

    public void setIntProperty(int propertyId, int areaId, int val) {}
}
