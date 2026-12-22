package com.android.server.cabinsense;

import android.car.Car;
import android.car.VehicleAreaType;
import android.car.hardware.CarPropertyValue;
import android.car.hardware.property.CarPropertyManager;
import android.content.Context;
import android.hardware.cabinsense.ICabinSense;
import android.hardware.cabinsense.ICabinSenseCallback;
import android.os.Binder;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.ICabinSenseManager;
import android.os.RemoteException;
import android.os.ServiceManager;
import android.util.Slog;

/**
 * CarService-layer bridge between the CabinSense @VintfStability AIDL HAL and
 * AAOS CarPropertyManager (VENDOR_DRIVER_ALERT_LEVEL = 0x21400101).
 *
 * Layering note:
 *   This service consumes android.car APIs (CarPropertyManager) and therefore
 *   belongs inside the CarService layer (com.android.car / carservice_app),
 *   NOT inside system_server. Host apps (e.g., CabinSenseActivity) subscribe
 *   to VENDOR_DRIVER_ALERT_LEVEL via CarPropertyManager; HAL alerts are
 *   propagated back to VHAL with loop prevention so the slice runs end to end.
 *
 * Uses direct Java AIDL stubs for HAL IPC (NOT JNI).
 */
public class CabinSenseService extends ICabinSenseManager.Stub {
    private static final String TAG = "CabinSenseService";
    private static final String HAL_INSTANCE = ICabinSense.DESCRIPTOR + "/default";
    private static final String PERMISSION_ACCESS = "android.car.permission.CAR_VENDOR_EXTENSION";

    // Verified bit layout: VENDOR(0x20000000) | GLOBAL(0x01000000) | INT32(0x00400000) | 0x0101
    public static final int VENDOR_DRIVER_ALERT_LEVEL = 0x21400101;

    private static final long RECONNECT_INITIAL_MS = 500L;
    private static final long RECONNECT_MAX_MS = 10_000L;

    private final Context mContext;
    // Lock order: mVhalDispatchLock -> mLock (never reversed).
    private final Object mVhalDispatchLock = new Object();
    private final Object mLock = new Object();
    private final HandlerThread mWorkerThread;
    private final Handler mWorkerHandler;

    private ICabinSense mHal;
    private IBinder mHalBinder;
    private long mHalConnectGen = 0L;
    private Car mCar;
    private CarPropertyManager mPropertyManager;
    private int mLatestAlertLevel = 0;
    private int mLastVhalLevel = Integer.MIN_VALUE;
    private int mLastHalLevel = Integer.MIN_VALUE;
    private long mReconnectDelayMs = RECONNECT_INITIAL_MS;
    private boolean mReleased = false;

    private final Runnable mReconnectRunnable = this::connectToHal;

    private final IBinder.DeathRecipient mHalDeathRecipient = () -> {
        Slog.w(TAG, "CabinSense AIDL HAL died; scheduling reconnect");
        final IBinder oldBinder;
        synchronized (mLock) {
            // Bump generation so an in-flight connectToHal() cannot overwrite state with a dead binder.
            mHalConnectGen++;
            oldBinder = mHalBinder;
            mHalBinder = null;
            mHal = null;
            mLastHalLevel = Integer.MIN_VALUE;
        }
        unlinkQuietly(oldBinder);
        scheduleReconnect();
    };

    private final ICabinSenseCallback mHalCallback = new ICabinSenseCallback.Stub() {
        @Override
        public void onAlertChanged(int level) {
            synchronized (mVhalDispatchLock) {
                final boolean shouldPushToVhal;
                synchronized (mLock) {
                    mLatestAlertLevel = level;
                    mLastHalLevel = level;
                    // Avoid echo loop if this level already came from VHAL.
                    shouldPushToVhal = (mLastVhalLevel != level);
                    if (shouldPushToVhal) {
                        mLastVhalLevel = level;
                    }
                }
                Slog.i(TAG, "HAL callback onAlertChanged: level=" + level);
                if (shouldPushToVhal) {
                    pushAlertToVhal(level);
                }
            }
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
                final boolean shouldForwardToHal;
                synchronized (mLock) {
                    mLatestAlertLevel = level;
                    mLastVhalLevel = level;
                    // Avoid echo loop if this level already originated in the HAL.
                    shouldForwardToHal = (mLastHalLevel != level);
                }
                if (shouldForwardToHal) {
                    forwardAlertToHal(level);
                }
            }

            @Override
            public void onErrorEvent(int propId, int zone) {
                Slog.w(TAG, "VHAL error event: propId=0x" + Integer.toHexString(propId)
                        + " zone=" + zone);
            }
        };

    public CabinSenseService(Context context) {
        this(context, null);
    }

    /**
     * CarService-friendly constructor allowing direct injection of CarPropertyManager
     * when hosted inside com.android.car (preferred over Car.createCar()).
     */
    public CabinSenseService(Context context, CarPropertyManager propertyManager) {
        mContext = context;
        mPropertyManager = propertyManager;
        mWorkerThread = new HandlerThread("CabinSenseBridge");
        mWorkerThread.start();
        mWorkerHandler = new Handler(mWorkerThread.getLooper());
    }

    /** Starts HAL connection (with death-recipient reconnect) and VHAL subscription. */
    public void start() {
        mWorkerHandler.post(() -> {
            connectToHal();
            final CarPropertyManager propMgr;
            final boolean released;
            synchronized (mLock) {
                released = mReleased;
                propMgr = mPropertyManager;
            }
            if (released) {
                return;
            }
            if (propMgr != null) {
                registerVhalCallback(propMgr);
            } else {
                connectToCarPropertyManagerAsync();
            }
        });
    }

    /** Unregisters callbacks, cancels reconnect timers, and releases resources cleanly. */
    public void release() {
        final ICabinSense hal;
        final IBinder binder;
        final CarPropertyManager propMgr;
        final Car car;
        synchronized (mLock) {
            mReleased = true;
            mHalConnectGen++;
            hal = mHal;
            binder = mHalBinder;
            propMgr = mPropertyManager;
            car = mCar;
            mHal = null;
            mHalBinder = null;
            mPropertyManager = null;
            mCar = null;
        }
        mWorkerHandler.removeCallbacks(mReconnectRunnable);

        if (hal != null) {
            try {
                hal.unregisterCallback(mHalCallback);
            } catch (RemoteException e) {
                Slog.w(TAG, "Failed to unregister HAL callback during release", e);
            }
        }
        unlinkQuietly(binder);
        if (propMgr != null) {
            propMgr.unregisterCallback(mVhalCallback);
        }
        if (car != null) {
            car.disconnect();
        }
        mWorkerThread.quitSafely();
    }

    private void unlinkQuietly(IBinder binder) {
        if (binder == null) {
            return;
        }
        try {
            binder.unlinkToDeath(mHalDeathRecipient, 0);
        } catch (java.util.NoSuchElementException ignored) {
            // Binder already died or was never linked.
        }
    }

    private void connectToHal() {
        final long gen;
        synchronized (mLock) {
            if (mReleased) {
                return;
            }
            gen = mHalConnectGen;
        }
        final IBinder binder = ServiceManager.checkService(HAL_INSTANCE);
        if (binder == null) {
            synchronized (mLock) {
                mHal = null;
                mHalBinder = null;
            }
            Slog.w(TAG, "CabinSense AIDL HAL not yet available: " + HAL_INSTANCE);
            scheduleReconnect();
            return;
        }

        final ICabinSense hal = ICabinSense.Stub.asInterface(binder);
        try {
            binder.linkToDeath(mHalDeathRecipient, 0);
            hal.registerCallback(mHalCallback);
            final boolean superseded;
            synchronized (mLock) {
                superseded = mReleased || mHalConnectGen != gen;
                if (!superseded) {
                    mHalBinder = binder;
                    mHal = hal;
                    mReconnectDelayMs = RECONNECT_INITIAL_MS;
                }
            }
            if (superseded) {
                try {
                    hal.unregisterCallback(mHalCallback);
                } catch (RemoteException ignored) {
                    // Binder may have died concurrently.
                }
                unlinkQuietly(binder);
                return;
            }
            Slog.i(TAG, "Connected to " + HAL_INSTANCE);
        } catch (RemoteException e) {
            Slog.e(TAG, "Failed to bind/register with HAL; retrying", e);
            unlinkQuietly(binder);
            scheduleReconnect();
        }
    }

    private void scheduleReconnect() {
        final long delay;
        synchronized (mLock) {
            if (mReleased) {
                return;
            }
            delay = mReconnectDelayMs;
            mReconnectDelayMs = Math.min(mReconnectDelayMs * 2L, RECONNECT_MAX_MS);
        }
        mWorkerHandler.removeCallbacks(mReconnectRunnable);
        mWorkerHandler.postDelayed(mReconnectRunnable, delay);
    }

    private void connectToCarPropertyManagerAsync() {
        final Car car = Car.createCar(
            mContext,
            mWorkerHandler,
            Car.CAR_WAIT_TIMEOUT_DO_NOT_WAIT,
            (connectedCar, ready) -> {
                if (!ready) {
                    Slog.w(TAG, "CarService disconnected; clearing CarPropertyManager");
                    synchronized (mLock) {
                        mPropertyManager = null;
                    }
                    return;
                }
                final CarPropertyManager propMgr =
                    (CarPropertyManager) connectedCar.getCarManager(Car.PROPERTY_SERVICE);
                if (propMgr != null) {
                    synchronized (mLock) {
                        if (mReleased) {
                            connectedCar.disconnect();
                            return;
                        }
                        mPropertyManager = propMgr;
                    }
                    registerVhalCallback(propMgr);
                }
            });
        synchronized (mLock) {
            if (mReleased) {
                if (car != null) {
                    car.disconnect();
                }
                return;
            }
            mCar = car;
        }
    }

    private void registerVhalCallback(CarPropertyManager propMgr) {
        final boolean ok = propMgr.registerCallback(
            mVhalCallback,
            VENDOR_DRIVER_ALERT_LEVEL,
            CarPropertyManager.SENSOR_RATE_ONCHANGE);
        if (ok) {
            Slog.i(TAG, "Subscribed to VENDOR_DRIVER_ALERT_LEVEL (0x"
                    + Integer.toHexString(VENDOR_DRIVER_ALERT_LEVEL) + ")");
        } else {
            Slog.e(TAG, "Failed to subscribe to VENDOR_DRIVER_ALERT_LEVEL (0x"
                    + Integer.toHexString(VENDOR_DRIVER_ALERT_LEVEL) + ")");
        }
    }

    private void pushAlertToVhal(int level) {
        final CarPropertyManager propMgr;
        synchronized (mLock) {
            propMgr = mPropertyManager;
        }
        if (propMgr == null) {
            Slog.w(TAG, "CarPropertyManager unavailable; cannot push HAL alert to VHAL");
            synchronized (mLock) {
                if (mLastVhalLevel == level) {
                    mLastVhalLevel = Integer.MIN_VALUE;
                }
            }
            return;
        }
        try {
            propMgr.setIntProperty(
                VENDOR_DRIVER_ALERT_LEVEL,
                VehicleAreaType.VEHICLE_AREA_TYPE_GLOBAL,
                level);
        } catch (RuntimeException e) {
            Slog.e(TAG, "Failed to propagate HAL alert level to VHAL", e);
            synchronized (mLock) {
                if (mLastVhalLevel == level) {
                    mLastVhalLevel = Integer.MIN_VALUE;
                }
            }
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
