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

DEV=Drivers/CMSIS/Device_ST_U0
mkdir -p build
"$CC" -mcpu=cortex-m0plus -mthumb -Os -g3 -Wall -Wextra -std=c11 \
    -DSTM32U031xx \
    -IDrivers/CMSIS/Include -I"$DEV/Include" \
    -ffunction-sections -fdata-sections \
    Src/main.c "$DEV/Source/Templates/system_stm32u0xx.c" "$DEV/Source/Templates/gcc/startup_stm32u031xx.s" \
    -T"$DEV/Source/Templates/gcc/linker/STM32U031xx_FLASH.ld" \
    -Wl,--gc-sections -Wl,-Map=build/tag_pilot.map --specs=nano.specs --specs=nosys.specs \
    -o build/tag_pilot.elf
"$BIN/arm-none-eabi-objcopy" -O ihex build/tag_pilot.elf build/tag_pilot.hex
"$BIN/arm-none-eabi-objcopy" -O binary build/tag_pilot.elf build/tag_pilot.bin
"$BIN/arm-none-eabi-size" build/tag_pilot.elf
echo "Built build/tag_pilot.hex"
