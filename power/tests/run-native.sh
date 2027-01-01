#!/bin/bash
set -eu
top=${ANDROID_BUILD_TOP:?Set ANDROID_BUILD_TOP to the ROM source root}
inc="$top/out/soong/.intermediates/hardware/interfaces/power/aidl/android.hardware.power-V6-ndk-source/gen/include"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
# The generated Android enum is real. The host does not read Android properties.
mkdir -p "$dir/cutils"
echo '#define PROP_VALUE_MAX 92' > "$dir/cutils/properties.h"
g++ -std=c++17 -Wall -Wextra -Werror -isystem "$inc" -I"$dir" \
    -I"$top/frameworks/native/libs/binder/ndk/include_cpp" \
    -I"$top/vendor/qcom/opensource/power" \
    "$(dirname "$0")/ModeTest.cpp" -o "$dir/ModeTest"
"$dir/ModeTest"
echo "Marble power lock tests passed"
