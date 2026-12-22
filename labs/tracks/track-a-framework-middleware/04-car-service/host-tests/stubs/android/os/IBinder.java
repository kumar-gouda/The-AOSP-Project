package android.os;

import java.util.NoSuchElementException;

/** Host-only stub for CabinSenseService concurrency tests (not Android runtime code). */
public interface IBinder {
    interface DeathRecipient {
        void binderDied();
    }

    void linkToDeath(DeathRecipient recipient, int flags) throws RemoteException;

    boolean unlinkToDeath(DeathRecipient recipient, int flags) throws NoSuchElementException;
}
