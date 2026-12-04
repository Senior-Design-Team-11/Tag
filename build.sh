#!/usr/bin/env bash
# Build the tag firmware -> build/tag_pilot.elf / .hex / .bin
# Uses arm-none-eabi-gcc from PATH, or the one bundled with STM32Cube for VS Code.
set -euo pipefail
cd "$(dirname "$0")"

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
    diagnostic) source_file=Src/tag_diag.c; target=build/tag-diag ;;
    *) echo "Usage: ./build.sh [pilot|diagnostic]" >&2; exit 2 ;;
esac

DEV=Drivers/CMSIS/Device_ST_U0
mkdir -p build
"$CC" -mcpu=cortex-m0plus -mthumb -Os -g3 -Wall -Wextra -std=c11 \
    -DSTM32U031xx \
    -IDrivers/CMSIS/Include -I"$DEV/Include" \
    -ffunction-sections -fdata-sections \
    "$source_file" "$DEV/Source/Templates/system_stm32u0xx.c" "$DEV/Source/Templates/gcc/startup_stm32u031xx.s" \
    -T"$DEV/Source/Templates/gcc/linker/STM32U031xx_FLASH.ld" \
    -Wl,--gc-sections -Wl,-Map="$target".map --specs=nano.specs --specs=nosys.specs \
    -o "$target".elf
"$BIN/arm-none-eabi-objcopy" -O ihex "$target".elf "$target".hex
"$BIN/arm-none-eabi-objcopy" -O binary "$target".elf "$target".bin
"$BIN/arm-none-eabi-size" "$target".elf
echo "Built ${target}.hex"
