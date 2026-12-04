#!/usr/bin/env bash
# Build the four demo tags by default, or the explicitly selected target.
# Uses arm-none-eabi-gcc from PATH, or the one bundled with STM32Cube for VS Code.
set -euo pipefail
cd "$(dirname "$0")"

if [[ $# -eq 0 ]]; then
    for name in Kathleen Allan Ava Max; do bash "./build.sh" "$name"; done
    exit 0
fi

CC="$(command -v arm-none-eabi-gcc || true)"
if [[ -z "$CC" ]]; then
    for c in "$HOME/Library/Application Support/stm32cube/bundles"/gnu-tools-for-stm32/*/bin/arm-none-eabi-gcc; do
        [[ -x "$c" ]] && CC="$c"
    done
fi
[[ -n "$CC" ]] || { echo "arm-none-eabi-gcc not found" >&2; exit 1; }
BIN="$(dirname "$CC")"

case "${1:-pilot}" in
    pilot) source_file=Src/main.c; target=build/tag_pilot ;;
    diagnostic|Kathleen|Allan|Ava|Max)
        case "$1" in
            Kathleen) tag_id=2026 ;;
            Allan) tag_id=6769 ;;
            Ava) tag_id=420 ;;
            Max) tag_id=1111 ;;
            diagnostic) tag_id=101 ;;
        esac
        source_file=Src/tag_diag.c
        target="build/streaming-$1-$tag_id"
        if [[ "$1" == diagnostic ]]; then target=build/streaming-tag-diag; fi ;;
    *) echo "Usage: ./build.sh [pilot|diagnostic|Kathleen|Allan|Ava|Max]" >&2; exit 2 ;;
esac

DEV=Drivers/CMSIS/Device_ST_U0
mkdir -p build
# Older GNU Arm linkers do not recognize the optional READONLY annotation.
sed 's/(READONLY)//g' "$DEV/Source/Templates/gcc/linker/STM32U031xx_FLASH.ld" > "$target.ld"
"$CC" -mcpu=cortex-m0plus -mthumb -Os -g3 -Wall -Wextra -std=c11 \
    -DTAG_ID="${tag_id:-101}" -DSTM32U031xx \
    -IDrivers/CMSIS/Include -I"$DEV/Include" \
    -ffunction-sections -fdata-sections \
    "$source_file" "$DEV/Source/Templates/system_stm32u0xx.c" "$DEV/Source/Templates/gcc/startup_stm32u031xx.s" \
    -T"$target.ld" \
    -Wl,--gc-sections -Wl,-Map="$target".map --specs=nano.specs --specs=nosys.specs \
    -o "$target".elf
"$BIN/arm-none-eabi-objcopy" -O ihex "$target".elf "$target".hex
"$BIN/arm-none-eabi-objcopy" -O binary "$target".elf "$target".bin
"$BIN/arm-none-eabi-size" "$target".elf
echo "Built ${target}.hex"
