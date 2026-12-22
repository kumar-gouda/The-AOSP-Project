package com.example.cabinsense.hmi;

import android.app.Activity;
import android.car.Car;
import android.car.hardware.CarPropertyValue;
import android.car.hardware.property.CarPropertyManager;
import android.os.Bundle;
import android.util.Log;
import android.widget.TextView;

/**
 * Minimal AAOS HMI client displaying live CabinSense driver alerts from
 * CarPropertyManager (VENDOR_DRIVER_ALERT_LEVEL = 0x21400101).
 */
public class CabinSenseActivity extends Activity {
    private static final String TAG = "CabinSenseHmi";
    // Matches Track A vhal_property_ids.hpp and CabinSenseProperties.json
    private static final int VENDOR_DRIVER_ALERT_LEVEL = 0x21400101;

    private Car mCar;
    private CarPropertyManager mPropertyManager;
    private TextView mStatusView;

    private final CarPropertyManager.CarPropertyEventCallback mCallback =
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
                runOnUiThread(() -> renderAlertLevel(level));
            }

            @Override
            public void onErrorEvent(int propId, int zone) {
                Log.w(TAG, "Property error propId=0x" + Integer.toHexString(propId)
                        + " zone=" + zone);
            }
        };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_cabinsense);
        mStatusView = findViewById(R.id.alert_status_text);
        renderAlertLevel(0);

        mCar = Car.createCar(
            this,
            null,
            Car.CAR_WAIT_TIMEOUT_DO_NOT_WAIT,
            (car, ready) -> {
                if (!ready) {
                    Log.w(TAG, "Car service disconnected");
                    mPropertyManager = null;
                    return;
                }
                mPropertyManager = (CarPropertyManager) car.getCarManager(Car.PROPERTY_SERVICE);
                if (mPropertyManager != null) {
                    final boolean ok = mPropertyManager.registerCallback(
                        mCallback,
                        VENDOR_DRIVER_ALERT_LEVEL,
                        CarPropertyManager.SENSOR_RATE_ONCHANGE);
                    if (!ok) {
                        Log.e(TAG, "Failed to subscribe to VENDOR_DRIVER_ALERT_LEVEL");
                    }
                }
            });
    }

    private void renderAlertLevel(int level) {
        final String label;
        switch (level) {
            case 1:
                label = "INFO (1)";
                break;
            case 2:
                label = "WARN (2)";
                break;
            case 3:
                label = "CRITICAL (3)";
                break;
            default:
                label = "NONE (0)";
                break;
        }
        mStatusView.setText(getString(R.string.alert_prefix) + label);
    }

    @Override
    protected void onDestroy() {
        if (mPropertyManager != null) {
            mPropertyManager.unregisterCallback(mCallback);
            mPropertyManager = null;
        }
        if (mCar != null) {
            mCar.disconnect();
            mCar = null;
        }
        super.onDestroy();
    }
}
