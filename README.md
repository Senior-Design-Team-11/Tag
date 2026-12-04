# Passive ranging tag firmware (STM32U031K8)

This branch builds Manchester ID tags at 50.08 bit/s. The current demo uses the [previous scanner and tag images](https://github.com/Senior-Design-Team-11/STM32/tree/main/firmware/02-earlier-demo). See the [streaming firmware guide](https://github.com/Senior-Design-Team-11/STM32/blob/main/bench/STREAMING.md) for the paired experimental binaries, compatibility and verification. Add `--streaming` to bench.py commands when using the experimental firmware.

Hardware: https://github.com/Senior-Design-Team-11/passive-ranging-tag-pcb

## Control the tag over the ST-LINK

Use PowerShell in the **scanner** repository's `bench` folder. With the externally powered tag connected to J1, run `python bench.py tag monitor` to read its current state. To reproduce the 29162 demo, run `python bench.py tag id --id 29162 --seconds 30`, then tap **DEV → READ ID** on the scanner. Use `python bench.py tag pilot` for the pilot tone and `python bench.py tag quiet` to stop broadcasting. Reset clears the temporary ID override.

[Full control instructions, image selection, and frame timing](https://github.com/Senior-Design-Team-11/STM32/blob/main/bench/TAG-CONTROLS.md)

## Demo firmware

Run `./build.sh` to build all four assigned images, or use `./build.sh Kathleen` for one. The paired scanner repository has [matching Manchester binaries](https://github.com/Senior-Design-Team-11/STM32/tree/main/firmware/03-dma-dev). The IDs are compiled into their respective images.

| Image | ID | Category |
|---|---:|---|
| Kathleen-2026.bin | 2026 | CMPE |
| Allan-6769.bin | 6769 | EE |
| Ava-420.bin | 420 | EE |
| Max-1111.bin | 1111 | EE |

The tag powers up listening. Each press of SW1 advances from listen to ID broadcast, to pilot, and back to listen. A held button advances once. Solid LED means the tag repeatedly backscatters its 16-bit ID and CRC. A blinking LED means the tag is emitting the approximately 2.14 kHz pilot. In listen mode the LED is off and PB3 stays low. A correctly addressed 10 kHz AM frame makes the LED blink three times, after which the tag continues listening. See the [TA demo guide](https://github.com/Senior-Design-Team-11/STM32/tree/main/bench/ta-checkoff) for the over-the-air tests still needed.

`./build.sh diagnostic` builds the generic SWD image with default ID 101. The [December 2 ID-broadcast firmware](https://github.com/Senior-Design-Team-11/STM32/blob/fe6f65ca03ab49416556e82e5f97c48409b6c6fb/bench/images/tag-diag.bin) booted into pilot mode and selected ID transmission via SWD. The [original pilot-only application](Src/main.c) remains available with `./build.sh pilot`.

## Pilot firmware: pilot-tone test (`Src/main.c`)

Toggles the ADG902 RF switch (SW_CTRL, PB3) at **2133 Hz, 1/3 duty**, forever, so the
scanner sees the tag's backscatter as a 2.13 kHz tone. The red LED (PA9) blinks
briefly once a second to show it's running. No downlink or ID yet.

## Build (Mac)

    ./build.sh pilot    # -> build/tag_pilot.hex (.elf, .bin)

Uses the STM32Cube for VS Code toolchain. CMSIS device files are in
`Drivers/CMSIS/Device_ST_U0` (from github.com/STMicroelectronics/cmsis-device-u0).

## Power and flash

- Bench supply on C18 (pad 1 = VDD, pad 2 = GND): **2.6 V, 10 mA limit. Never above
  2.7 V**: the ADG902 is rated 2.75 V max.
- ST-LINK + TC2030-NL on J1. J1 has **no reset line**: always connect in hot-plug
  mode with software reset.

Windows PowerShell (STM32_Programmer_CLI from STM32CubeIDE):

    $cli = Get-ChildItem C:\ST -Recurse -Filter STM32_Programmer_CLI.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    & $cli -c port=SWD mode=HOTPLUG freq=480 -w tag_pilot.hex -v -rst

A good connection shows `Voltage : ~2.6V` and `Device name : STM32U0xx`.

## Check it works

- LED: short blink every second.
- Scope on PB3 / ADG902 pin 2 (SW_CTRL): 2.13 kHz square wave, high 156 us, low 312 us.
- Current at 2.6 V: about 1 mA.

## Pins (UFQFPN32)

| Pin | Port | Net | Use |
|---|---|---|---|
| 26 | PB3 | SW_CTRL | ADG902 control (high = switch closed) |
| 19 | PA9 | LED_C | red LED -> 10 k -> GND (high = on) |
| 27 | PB4 | DATA | downlink comparator output (TLV7031) |
| 28 | PB5 | ID_SET | SW1 |
| 23/24 | PA13/PA14 | SWDIO/SWCLK | debug (J1) |
