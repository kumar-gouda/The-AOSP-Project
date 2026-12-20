package android.hardware.cabinsense;

/**
 * Asynchronous callback delivered from the CabinSense vendor HAL to clients.
 */
@VintfStability
oneway interface ICabinSenseCallback {
    /**
     * Called when the evaluated driver alert level changes (0=NONE..3=CRITICAL).
     */
    void onAlertChanged(in int level);
}
