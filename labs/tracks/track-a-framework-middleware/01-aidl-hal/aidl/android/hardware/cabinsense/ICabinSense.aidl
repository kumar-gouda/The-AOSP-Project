package android.hardware.cabinsense;

import android.hardware.cabinsense.ICabinSenseCallback;

/**
 * @VintfStability AIDL HAL interface for CabinSense telemetry & driver alerts.
 */
@VintfStability
interface ICabinSense {
    int getAlertLevel();
    void setMonitoringEnabled(in boolean enabled);
    boolean isMonitoringEnabled();
    void reportAlertLevel(in int level);
    void registerCallback(in ICabinSenseCallback callback);
    void unregisterCallback(in ICabinSenseCallback callback);
}
