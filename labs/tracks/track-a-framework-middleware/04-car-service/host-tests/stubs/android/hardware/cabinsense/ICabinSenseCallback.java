package android.hardware.cabinsense;

import android.os.RemoteException;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public interface ICabinSenseCallback {
    int VERSION = 1;
    String HASH = "host-test-stub";

    void onAlertChanged(int level) throws RemoteException;
    int getInterfaceVersion();
    String getInterfaceHash();

    abstract class Stub implements ICabinSenseCallback {}
}
