package android.os;

/** Host-only stub matching aidl/android/os/ICabinSenseManager.aidl (not Android runtime code). */
public interface ICabinSenseManager {
    int getAlertLevel();
    void setMonitoringEnabled(boolean enabled);
    boolean isMonitoringEnabled();

    abstract class Stub implements ICabinSenseManager {}
}
