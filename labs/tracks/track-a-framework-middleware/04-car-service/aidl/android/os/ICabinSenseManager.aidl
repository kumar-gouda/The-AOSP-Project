package android.os;

/**
 * CarService-layer (carservice_app) AIDL interface exposing CabinSense controls
 * to privileged automotive clients.
 * {@hide}
 */
interface ICabinSenseManager {
    int getAlertLevel();
    void setMonitoringEnabled(in boolean enabled);
    boolean isMonitoringEnabled();
}
