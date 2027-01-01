# AxDragonite on Marble

This build keeps the four experimental CPU floors **off**. The one-way power HAL cannot report a failed lock to AxDragonite. The SDK changes restore first-request fallback for app starts, UI animation, System UI and flings. They do not change the benchmark scene table.

## Apply once per source checkout

The two patches belong to separate upstream projects. A device-tree sync alone does not apply them. From the Android root with clean projects, check both before applying either.

```sh
p="$PWD/device/xiaomi/marble/power"
git -C axion_sdk apply --check "$p/patches/axion-sdk.patch" &&
git -C vendor/qcom/opensource/power apply --check "$p/patches/qti-power.patch" &&
git -C axion_sdk apply "$p/patches/axion-sdk.patch" &&
git -C vendor/qcom/opensource/power apply "$p/patches/qti-power.patch"
```

Tested source bases are Axion SDK cfa8238 and QTI power d90ed55. Use the same commands with `apply -R --check` to check for already applied patches. Reverse with `apply -R` on those exact patches for rollback.

The board flag makes QTI's support bitmap follow isModeSupported for these four modes. Without the QTI patch that flag has no effect. Without the SDK patch a rejected first request can still skip fallback. The SDK scopes cleanup to marble and marblein. Normal release cancels the watchdog. Lost fallback owners expire after five seconds for launch and one second for the other UI scenes. System UI one-shot boosts retain no empty session.

## Verify

After building the Android V6 power headers, from the Android root run

```sh
ANDROID_BUILD_TOP="$PWD" device/xiaomi/marble/power/tests/run-native.sh
ANDROID_BUILD_TOP="$PWD" device/xiaomi/marble/power/tests/run-sdk.sh
```

The native test uses generated mode constants and a fake lock backend. It tests the isolated experimental windows, expiry and failed handles. The JVM test runs the patched AxDragoniteExt against test doubles. Neither test measures frame pacing or energy.

Do not enable the experimental library by changing only the support predicate. First establish a bounded independent fallback for a failed vendor call, a bound on delayed delivery, reliable saver and thermal cancellation, and per-mode verification on hardware. A successful Binder dispatch does not prove a successful boost. Keep the existing QTI service and thermal policy.
