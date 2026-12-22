# Host JVM Tests for `CabinSenseService.java`

Compiles and runs the **real** [`../java/com/android/server/cabinsense/CabinSenseService.java`](../java/com/android/server/cabinsense/CabinSenseService.java) against minimal host-only Android/Car/AIDL stubs in `stubs/`.

> **Scope note (`HOST-TESTED` only):** These stubs are strictly for testing Java concurrency, generation guards, echo-loop prevention, lifecycle cleanup, and permission checks on a host JDK. They are excluded from `../Android.bp` (`srcs` only matches `aidl/**/*.aidl` and `java/**/*.java`) and do **not** replace on-device `CarService` / VHAL / VTS testing.

## Run

```bash
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
find labs/tracks/track-a-framework-middleware/04-car-service/host-tests -name '*.java' > "$TMP/sources.txt"
echo labs/tracks/track-a-framework-middleware/04-car-service/java/com/android/server/cabinsense/CabinSenseService.java >> "$TMP/sources.txt"
javac -Xlint:all -d "$TMP/classes" @"$TMP/sources.txt"
java -cp "$TMP/classes" com.android.server.cabinsense.CabinSenseServiceHostTest
```
