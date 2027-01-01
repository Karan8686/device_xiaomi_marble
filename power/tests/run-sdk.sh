#!/bin/bash
set -eu
root=${ANDROID_BUILD_TOP:?Set ANDROID_BUILD_TOP to the ROM source root}
sdk=${1:-$root/axion_sdk}
export JAVA_HOME="$root/prebuilts/jdk/jdk21/linux-x86"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
"$root/external/kotlinc/bin/kotlinc" -nowarn "$(dirname "$0")"/jvm/*.kt \
    "$sdk/ax_dragonite/ax_dragonite_server/src/com/android/server/axdragonite/AxDragoniteExt.kt" \
    -d "$dir/test.jar"
"$JAVA_HOME/bin/java" -cp "$dir/test.jar:$root/external/kotlinc/lib/kotlin-stdlib.jar" com.android.server.axdragonite.CheckKt
