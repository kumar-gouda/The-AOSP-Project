package android.os;

/**
 * System-server AIDL interface exposing CabinSense alerts to privileged apps.
 * {@hide}
 */
interface ICabinSenseManager {
    int getAlertLevel();
    void setMonitoringEnabled(in boolean enabled);
    boolean isMonitoringEnabled();
}
