#!/bin/sh
# Build and run the touch guard unit test on the host.
set -e
cd "$(dirname "$0")/../.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=gnu11 -Wall -Wextra -Werror -fsanitize=undefined \
    -fno-sanitize-recover=all -Isrc/stm32 -o "$out/t" \
    test/touch_guard/test_guard.c src/stm32/cartographer_touch.c \
    src/stm32/cartographer_touch_guard.c
"$out/t"
