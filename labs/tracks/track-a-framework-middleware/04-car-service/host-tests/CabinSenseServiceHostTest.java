package com.android.server.cabinsense;

import android.car.Car;
import android.car.VehicleAreaType;
import android.car.hardware.CarPropertyValue;
import android.car.hardware.property.CarPropertyManager;
import android.content.Context;
import android.hardware.cabinsense.ICabinSense;
import android.hardware.cabinsense.ICabinSenseCallback;
import android.os.IBinder;
import android.os.RemoteException;
import android.os.ServiceManager;
import android.util.Slog;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

/**
 * Host JVM concurrency & contract test harness compiling the real
 * CabinSenseService.java against minimal stubs in host-tests/stubs/.
 *
 * Clearly HOST-TESTED only (does NOT replace on-device CarService/VHAL/VTS tests).
 */
public class CabinSenseServiceHostTest {
    private static final String HAL_INSTANCE = ICabinSense.DESCRIPTOR + "/default";
    private static int sPassed = 0;

    static final class FakeHal implements IBinder, ICabinSense {
        final AtomicReference<DeathRecipient> deathRecipient = new AtomicReference<>();
        final AtomicReference<ICabinSenseCallback> callback = new AtomicReference<>();
        final AtomicInteger registerCalls = new AtomicInteger();
        final AtomicInteger unregisterCalls = new AtomicInteger();
        final AtomicInteger unlinkCalls = new AtomicInteger();
        final AtomicInteger reportCalls = new AtomicInteger();
        final AtomicInteger lastReported = new AtomicInteger(Integer.MIN_VALUE);
        final AtomicInteger alertLevel = new AtomicInteger(0);
        final AtomicBoolean monitoring = new AtomicBoolean(false);

        volatile CountDownLatch onRegisterEntered;
        volatile CountDownLatch blockRegisterRelease;
        volatile boolean echoReportToCallback = false;

        @Override
        public void linkToDeath(DeathRecipient recipient, int flags) {
            deathRecipient.set(recipient);
        }

        @Override
        public boolean unlinkToDeath(DeathRecipient recipient, int flags) {
            unlinkCalls.incrementAndGet();
            return deathRecipient.compareAndSet(recipient, null);
        }

        @Override
        public void registerCallback(ICabinSenseCallback cb) throws RemoteException {
            registerCalls.incrementAndGet();
            callback.set(cb);
            if (onRegisterEntered != null) {
                onRegisterEntered.countDown();
            }
            if (blockRegisterRelease != null) {
                try {
                    if (!blockRegisterRelease.await(5, TimeUnit.SECONDS)) {
                        throw new AssertionError("blockRegisterRelease timed out");
                    }
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    throw new RuntimeException(e);
                }
            }
        }

        @Override
        public void unregisterCallback(ICabinSenseCallback cb) {
            unregisterCalls.incrementAndGet();
            callback.compareAndSet(cb, null);
        }

        @Override
        public void reportAlertLevel(int level) throws RemoteException {
            reportCalls.incrementAndGet();
            lastReported.set(level);
            alertLevel.set(level);
            ICabinSenseCallback cb = callback.get();
            if (echoReportToCallback && cb != null) {
                cb.onAlertChanged(level);
            }
        }

        @Override
        public int getAlertLevel() {
            return alertLevel.get();
        }

        @Override
        public void setMonitoringEnabled(boolean enabled) {
            monitoring.set(enabled);
        }

        @Override
        public boolean isMonitoringEnabled() {
            return monitoring.get();
        }
    }

    static final class FakeCarPropertyManager extends CarPropertyManager {
        final AtomicReference<CarPropertyEventCallback> callback = new AtomicReference<>();
        final AtomicInteger setCalls = new AtomicInteger();
        final AtomicInteger unregisterCalls = new AtomicInteger();
        final AtomicInteger inFlight = new AtomicInteger();
        final AtomicInteger maxInFlight = new AtomicInteger();
        final List<Integer> writtenLevels = Collections.synchronizedList(new ArrayList<>());

        volatile boolean registerResult = true;
        volatile boolean echoSetToCallback = false;
        volatile long sleepOnLevel1Ms = 0L;
        volatile CountDownLatch level1Started;
        volatile CountDownLatch allWritesDone;

        @Override
        public boolean registerCallback(CarPropertyEventCallback cb, int propertyId, float rate) {
            assertEq(CabinSenseService.VENDOR_DRIVER_ALERT_LEVEL, propertyId, "VHAL property ID");
            if (!registerResult) {
                return false;
            }
            callback.set(cb);
            return true;
        }

        @Override
        public void unregisterCallback(CarPropertyEventCallback cb) {
            unregisterCalls.incrementAndGet();
            callback.compareAndSet(cb, null);
        }

        @Override
        public void setIntProperty(int propertyId, int areaId, int val) {
            assertEq(CabinSenseService.VENDOR_DRIVER_ALERT_LEVEL, propertyId, "setIntProperty ID");
            assertEq(VehicleAreaType.VEHICLE_AREA_TYPE_GLOBAL, areaId, "setIntProperty area");
            int active = inFlight.incrementAndGet();
            maxInFlight.accumulateAndGet(active, Math::max);
            try {
                if (val == 1 && sleepOnLevel1Ms > 0L) {
                    if (level1Started != null) {
                        level1Started.countDown();
                    }
                    Thread.sleep(sleepOnLevel1Ms);
                }
                writtenLevels.add(val);
                setCalls.incrementAndGet();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                throw new RuntimeException(e);
            } finally {
                inFlight.decrementAndGet();
            }
            if (allWritesDone != null) {
                allWritesDone.countDown();
            }
            CarPropertyEventCallback cb = callback.get();
            if (echoSetToCallback && cb != null) {
                cb.onChangeEvent(new CarPropertyValue<>(propertyId, val));
            }
        }
    }

    private static void resetGlobals() {
        ServiceManager.clearForTest();
        Car.setFactoryForTest(null);
        Slog.clearForTest();
    }

    private static void awaitCondition(String label, java.util.function.BooleanSupplier cond,
            long timeoutMs) throws InterruptedException {
        long deadline = System.currentTimeMillis() + timeoutMs;
        while (System.currentTimeMillis() < deadline) {
            if (cond.getAsBoolean()) {
                return;
            }
            Thread.sleep(10L);
        }
        throw new AssertionError("Timed out waiting for: " + label);
    }

    private static void assertTrue(boolean cond, String msg) {
        if (!cond) {
            throw new AssertionError("ASSERT FAILED: " + msg);
        }
    }

    private static void assertEq(Object expected, Object actual, String msg) {
        if (!java.util.Objects.equals(expected, actual)) {
            throw new AssertionError("ASSERT FAILED: " + msg + " (expected=" + expected
                    + ", actual=" + actual + ")");
        }
    }

    private static void testEchoLoopPrevention() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        hal.echoReportToCallback = true;
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        propMgr.echoSetToCallback = true;

        CabinSenseService svc = new CabinSenseService(new Context(), propMgr);
        svc.start();
        awaitCondition("HAL + VHAL registered",
                () -> hal.callback.get() != null && propMgr.callback.get() != null, 2000L);

        // Direction 1: HAL -> VHAL (echo back to VHAL callback must NOT bounce to HAL)
        hal.callback.get().onAlertChanged(2);
        assertEq(1, propMgr.setCalls.get(), "HAL->VHAL writes once");
        assertEq(2, propMgr.writtenLevels.get(0), "HAL->VHAL level");
        assertEq(0, hal.reportCalls.get(), "Echo back to HAL suppressed");

        // Direction 2: VHAL -> HAL (echo back to HAL callback must NOT bounce to VHAL)
        propMgr.callback.get().onChangeEvent(
                new CarPropertyValue<>(CabinSenseService.VENDOR_DRIVER_ALERT_LEVEL, 3));
        assertEq(1, hal.reportCalls.get(), "VHAL->HAL forwards once");
        assertEq(3, hal.lastReported.get(), "VHAL->HAL level");
        assertEq(1, propMgr.setCalls.get(), "Echo back to VHAL suppressed");

        svc.release();
        assertEq(1, hal.unregisterCalls.get(), "HAL callback unregistered on release");
        assertEq(1, propMgr.unregisterCalls.get(), "VHAL callback unregistered on release");
    }

    private static void testRegisterVhalCallbackFailureHandledCleanly() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        propMgr.registerResult = false;

        CabinSenseService svc = new CabinSenseService(new Context(), propMgr);
        svc.start();
        awaitCondition("Slog error recorded on registerCallback=false",
                () -> Slog.getErrorsForTest().stream().anyMatch(s -> s.contains("Failed to subscribe")),
                2000L);
        svc.release();
    }

    private static void testGenerationGuardPreventsStaleBinderOverwrite() throws Exception {
        resetGlobals();
        FakeHal staleHal = new FakeHal();
        staleHal.alertLevel.set(99);
        staleHal.onRegisterEntered = new CountDownLatch(1);
        staleHal.blockRegisterRelease = new CountDownLatch(1);
        ServiceManager.setServiceForTest(HAL_INSTANCE, staleHal);

        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        CabinSenseService svc = new CabinSenseService(new Context(), propMgr);
        svc.start();

        assertTrue(staleHal.onRegisterEntered.await(2, TimeUnit.SECONDS),
                "Entered stale registerCallback");

        // Swap to healthy HAL before death notification fires reconnect.
        FakeHal healthyHal = new FakeHal();
        healthyHal.alertLevel.set(4);
        ServiceManager.setServiceForTest(HAL_INSTANCE, healthyHal);

        // Death notification bumps mHalConnectGen while connectToHal() is in flight.
        IBinder.DeathRecipient dr = staleHal.deathRecipient.get();
        assertTrue(dr != null, "DeathRecipient linked before registerCallback");
        dr.binderDied();

        // Now let the stale connectToHal() finish; it must discard staleHal.
        staleHal.blockRegisterRelease.countDown();
        awaitCondition("staleHal unregistered and unlinked",
                () -> staleHal.unregisterCalls.get() == 1 && staleHal.unlinkCalls.get() == 1, 2000L);

        // Reconnect must pick up healthyHal (500ms initial backoff).
        awaitCondition("reconnected to healthyHal", () -> healthyHal.callback.get() != null, 2500L);
        assertEq(4, svc.getAlertLevel(), "getAlertLevel reads healthyHal, never staleHal");
        svc.release();
    }

    private static void testReleaseDuringInFlightConnectCleansUp() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        hal.onRegisterEntered = new CountDownLatch(1);
        hal.blockRegisterRelease = new CountDownLatch(1);
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        CabinSenseService svc = new CabinSenseService(new Context(), propMgr);
        svc.start();

        assertTrue(hal.onRegisterEntered.await(2, TimeUnit.SECONDS), "Entered registerCallback");
        svc.release();
        hal.blockRegisterRelease.countDown();

        awaitCondition("in-flight HAL unregistered and unlinked after release()",
                () -> hal.unregisterCalls.get() == 1 && hal.unlinkCalls.get() == 1, 2000L);
        assertEq(0, svc.getAlertLevel(), "No stale HAL retained after release()");
    }

    private static void testConcurrentHalAlertsSerializedInOrder() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        propMgr.sleepOnLevel1Ms = 120L;
        propMgr.level1Started = new CountDownLatch(1);
        propMgr.allWritesDone = new CountDownLatch(2);

        CabinSenseService svc = new CabinSenseService(new Context(), propMgr);
        svc.start();
        awaitCondition("HAL + VHAL registered",
                () -> hal.callback.get() != null && propMgr.callback.get() != null, 2000L);

        ICabinSenseCallback cb = hal.callback.get();
        Thread t1 = new Thread(() -> {
            try {
                cb.onAlertChanged(1);
            } catch (RemoteException e) {
                throw new RuntimeException(e);
            }
        });
        Thread t2 = new Thread(() -> {
            try {
                cb.onAlertChanged(2);
            } catch (RemoteException e) {
                throw new RuntimeException(e);
            }
        });

        t1.start();
        assertTrue(propMgr.level1Started.await(2, TimeUnit.SECONDS), "level 1 write entered");
        t2.start();
        assertTrue(propMgr.allWritesDone.await(3, TimeUnit.SECONDS), "both writes finished");
        t1.join(1000L);
        t2.join(1000L);

        assertEq(1, propMgr.maxInFlight.get(), "VHAL writes serialized (maxInFlight == 1)");
        assertEq(2, propMgr.writtenLevels.size(), "Both alert levels written");
        assertEq(1, propMgr.writtenLevels.get(0), "First write completed before second");
        assertEq(2, propMgr.writtenLevels.get(1), "Second write follows first");
        assertEq(0, hal.reportCalls.get(), "Concurrent HAL->VHAL writes did not echo back to HAL");
        svc.release();
    }

    private static void testPermissionEnforcement() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        hal.alertLevel.set(2);
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        Context ctx = new Context();
        ctx.setAllowPermissionForTest(false);
        CabinSenseService svc = new CabinSenseService(ctx, new FakeCarPropertyManager());
        svc.start();
        awaitCondition("HAL registered", () -> hal.callback.get() != null, 2000L);

        for (Runnable call : new Runnable[] {
            svc::getAlertLevel,
            () -> svc.setMonitoringEnabled(true),
            svc::isMonitoringEnabled
        }) {
            boolean threw = false;
            try {
                call.run();
            } catch (SecurityException expected) {
                threw = true;
            }
            assertTrue(threw, "Expected SecurityException without CAR_VENDOR_EXTENSION");
        }
        assertTrue(!hal.monitoring.get(), "Denied call did not mutate HAL");
        svc.release();
    }

    private static void testReleaseDuringAsyncCarCreateDisconnectsCar() throws Exception {
        resetGlobals();
        FakeHal hal = new FakeHal();
        ServiceManager.setServiceForTest(HAL_INSTANCE, hal);

        AtomicInteger disconnects = new AtomicInteger();
        FakeCarPropertyManager propMgr = new FakeCarPropertyManager();
        AtomicReference<Car.CarServiceLifecycleListener> listenerRef = new AtomicReference<>();
        Car fakeCar = new Car() {
            @Override
            public Object getCarManager(String serviceName) {
                return PROPERTY_SERVICE.equals(serviceName) ? propMgr : null;
            }

            @Override
            public void disconnect() {
                disconnects.incrementAndGet();
            }
        };
        Car.setFactoryForTest((ctx, handler, timeout, listener) -> {
            listenerRef.set(listener);
            return fakeCar;
        });

        CabinSenseService svc = new CabinSenseService(new Context());
        svc.start();
        awaitCondition("Car.createCar invoked", () -> listenerRef.get() != null, 2000L);

        svc.release();
        // Simulate late async CarService callback firing after release().
        listenerRef.get().onLifecycleChanged(fakeCar, true);

        assertTrue(disconnects.get() >= 1, "Late Car callback disconnected after release()");
        assertTrue(propMgr.callback.get() == null, "No VHAL callback registered after release()");
    }

    public static void main(String[] args) throws Exception {
        String[] names = {
            "echoLoopPrevention",
            "registerVhalCallbackFailureHandledCleanly",
            "generationGuardPreventsStaleBinderOverwrite",
            "releaseDuringInFlightConnectCleansUp",
            "concurrentHalAlertsSerializedInOrder",
            "permissionEnforcement",
            "releaseDuringAsyncCarCreateDisconnectsCar",
        };
        RunnableEx[] tests = {
            CabinSenseServiceHostTest::testEchoLoopPrevention,
            CabinSenseServiceHostTest::testRegisterVhalCallbackFailureHandledCleanly,
            CabinSenseServiceHostTest::testGenerationGuardPreventsStaleBinderOverwrite,
            CabinSenseServiceHostTest::testReleaseDuringInFlightConnectCleansUp,
            CabinSenseServiceHostTest::testConcurrentHalAlertsSerializedInOrder,
            CabinSenseServiceHostTest::testPermissionEnforcement,
            CabinSenseServiceHostTest::testReleaseDuringAsyncCarCreateDisconnectsCar,
        };
        for (int i = 0; i < tests.length; i++) {
            tests[i].run();
            sPassed++;
            System.out.println("  [PASS] " + names[i]);
        }
        System.out.println("CabinSenseServiceHostTest: " + sPassed + "/" + tests.length + " passed (HOST-TESTED).");
    }

    @FunctionalInterface
    interface RunnableEx {
        void run() throws Exception;
    }
}
