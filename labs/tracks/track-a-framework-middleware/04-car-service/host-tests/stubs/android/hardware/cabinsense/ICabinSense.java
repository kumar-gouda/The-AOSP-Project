package android.hardware.cabinsense;

import android.os.IBinder;
import android.os.RemoteException;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public interface ICabinSense {
    String DESCRIPTOR = "android.hardware.cabinsense.ICabinSense";

    void registerCallback(ICabinSenseCallback callback) throws RemoteException;
    void unregisterCallback(ICabinSenseCallback callback) throws RemoteException;
    void reportAlertLevel(int level) throws RemoteException;
    int getAlertLevel() throws RemoteException;
    void setMonitoringEnabled(boolean enabled) throws RemoteException;
    boolean isMonitoringEnabled() throws RemoteException;

    final class Stub {
        public static ICabinSense asInterface(IBinder binder) {
            return (ICabinSense) binder;
        }
    }
}
