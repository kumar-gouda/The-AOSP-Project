package com.android.server.cabinsense;

import android.car.Car;
import android.car.hardware.CarPropertyValue;
import android.car.hardware.property.CarPropertyManager;
import android.content.Context;
import android.hardware.cabinsense.ICabinSense;
import android.hardware.cabinsense.ICabinSenseCallback;
import android.os.Binder;
import android.os.IBinder;
import android.os.ICabinSenseManager;
import android.os.RemoteException;
import android.os.ServiceManager;
import android.util.Slog;

/**
 * Framework service bridging CabinSense @VintfStability AIDL HAL and AAOS
 * CarPropertyManager (VENDOR_DRIVER_ALERT_LEVEL = 0x21400101).
 *
 * Notice: Calls the AIDL HAL directly via generated Java AIDL stub (NOT JNI).
 */
public class CabinSenseService extends ICabinSenseManager.Stub {
    private static final String TAG = "CabinSenseService";
    private static final String HAL_INSTANCE = ICabinSense.DESCRIPTOR + "/default";
    private static final String PERMISSION_ACCESS = "android.car.permission.CAR_VENDOR_EXTENSION";

    // Verified bit layout: VENDOR(0x20000000) | GLOBAL(0x01000000) | INT32(0x00400000) | 0x0101
    public static final int VENDOR_DRIVER_ALERT_LEVEL = 0x21400101;

    private final Context mContext;
    private final Object mLock = new Object();
    private ICabinSense mHal;
    private Car mCar;
    private CarPropertyManager mPropertyManager;
    private int mLatestAlertLevel = 0;

    private final ICabinSenseCallback mHalCallback = new ICabinSenseCallback.Stub() {
        @Override
        public void onAlertChanged(int level) {
            synchronized (mLock) {
                mLatestAlertLevel = level;
            }
            Slog.i(TAG, "HAL callback onAlertChanged: level=" + level);
        }

        @Override
        public int getInterfaceVersion() {
            return ICabinSenseCallback.VERSION;
        }

        @Override
        public String getInterfaceHash() {
            return ICabinSenseCallback.HASH;
        }
    };

    private final CarPropertyManager.CarPropertyEventCallback mVhalCallback =
        new CarPropertyManager.CarPropertyEventCallback() {
            @Override
            public void onChangeEvent(CarPropertyValue value) {
                if (value == null || value.getPropertyId() != VENDOR_DRIVER_ALERT_LEVEL) {
                    return;
                }
                final Object raw = value.getValue();
                if (!(raw instanceof Integer)) {
                    return;
                }
                final int level = (Integer) raw;
                synchronized (mLock) {
                    mLatestAlertLevel = level;
                }
                forwardAlertToHal(level);
            }

            @Override
            public void onErrorEvent(int propId, int zone) {
                Slog.w(TAG, "VHAL error event: propId=0x" + Integer.toHexString(propId)
                        + " zone=" + zone);
            }
        };

    public CabinSenseService(Context context) {
        mContext = context;
        connectToHal();
        connectToCarPropertyManager();
    }

    private void connectToHal() {
        final IBinder binder = ServiceManager.waitForDeclaredService(HAL_INSTANCE);
        if (binder == null) {
            Slog.w(TAG, "CabinSense AIDL HAL not declared: " + HAL_INSTANCE);
            return;
        }
        final ICabinSense hal = ICabinSense.Stub.asInterface(binder);
        synchronized (mLock) {
            mHal = hal;
        }
        try {
            hal.registerCallback(mHalCallback);
            Slog.i(TAG, "Connected to " + HAL_INSTANCE);
        } catch (RemoteException e) {
            Slog.e(TAG, "Failed to register HAL callback", e);
        }
    }

    private void connectToCarPropertyManager() {
        mCar = Car.createCar(mContext);
        if (mCar == null) {
            Slog.w(TAG, "Car service unavailable");
            return;
        }
        mPropertyManager = (CarPropertyManager) mCar.getCarManager(Car.PROPERTY_SERVICE);
        if (mPropertyManager != null) {
            mPropertyManager.registerCallback(
                mVhalCallback,
                VENDOR_DRIVER_ALERT_LEVEL,
                CarPropertyManager.SENSOR_RATE_ONCHANGE);
            Slog.i(TAG, "Subscribed to VENDOR_DRIVER_ALERT_LEVEL (0x"
                    + Integer.toHexString(VENDOR_DRIVER_ALERT_LEVEL) + ")");
        }
    }

    private void forwardAlertToHal(int level) {
        final ICabinSense hal;
        synchronized (mLock) {
            hal = mHal;
        }
        if (hal == null) {
            return;
        }
        final long ident = Binder.clearCallingIdentity();
        try {
            hal.reportAlertLevel(level);
        } catch (RemoteException e) {
            Slog.e(TAG, "Failed to forward alert level to HAL", e);
        } finally {
            Binder.restoreCallingIdentity(ident);
        }
    }

    @Override
    public int getAlertLevel() {
        enforceCallingPermission();
        final ICabinSense hal;
        final int cached;
        synchronized (mLock) {
            hal = mHal;
            cached = mLatestAlertLevel;
        }
        if (hal == null) {
            return cached;
        }
        final long ident = Binder.clearCallingIdentity();
        try {
            return hal.getAlertLevel();
        } catch (RemoteException e) {
            Slog.e(TAG, "HAL getAlertLevel failed; returning cached value", e);
            return cached;
        } finally {
            Binder.restoreCallingIdentity(ident);
        }
    }

    @Override
    public void setMonitoringEnabled(boolean enabled) {
        enforceCallingPermission();
        final ICabinSense hal;
        synchronized (mLock) {
            hal = mHal;
        }
        if (hal == null) {
            return;
        }
        final long ident = Binder.clearCallingIdentity();
        try {
            hal.setMonitoringEnabled(enabled);
        } catch (RemoteException e) {
            Slog.e(TAG, "HAL setMonitoringEnabled failed", e);
        } finally {
            Binder.restoreCallingIdentity(ident);
        }
    }

    @Override
    public boolean isMonitoringEnabled() {
        enforceCallingPermission();
        final ICabinSense hal;
        synchronized (mLock) {
            hal = mHal;
        }
        if (hal == null) {
            return false;
        }
        final long ident = Binder.clearCallingIdentity();
        try {
            return hal.isMonitoringEnabled();
        } catch (RemoteException e) {
            Slog.e(TAG, "HAL isMonitoringEnabled failed", e);
            return false;
        } finally {
            Binder.restoreCallingIdentity(ident);
        }
    }

    private void enforceCallingPermission() {
        mContext.enforceCallingOrSelfPermission(
            PERMISSION_ACCESS,
            "Caller must hold " + PERMISSION_ACCESS + " to access CabinSenseService");
    }
}
