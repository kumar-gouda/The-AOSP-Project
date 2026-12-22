package android.car.hardware;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class CarPropertyValue<T> {
    private final int mPropertyId;
    private final T mValue;

    public CarPropertyValue(int propertyId, T value) {
        mPropertyId = propertyId;
        mValue = value;
    }

    public int getPropertyId() {
        return mPropertyId;
    }

    public T getValue() {
        return mValue;
    }
}
