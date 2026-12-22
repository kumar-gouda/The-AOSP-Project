package android.os;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public class RemoteException extends Exception {
    public RemoteException() {
        super();
    }

    public RemoteException(String message) {
        super(message);
    }
}
