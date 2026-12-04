# Passive ranging tag firmware (STM32U031K8)

Hardware: https://github.com/Senior-Design-Team-11/passive-ranging-tag-pcb

## Bench diagnostic firmware

Run `./build.sh diagnostic` to build the STM32U031 diagnostic image from `Src/tag_diag.c`. The default build still produces the pilot image. The diagnostic image boots into pilot mode, accepts a 16-bit transmit ID over SWD, logs VDD using VREFINT and counts comparator edges on PB4 using TIM3. The downlink monitor records edge counts in approximately 100 ms windows. The scanner decoded a blind tag transmission of ID 29162 during the externally powered bench trial.

The matching scanner branch contains the Windows build, verified flash images, restoration instructions, bench results and TIDR register. [Bench guide](https://github.com/Senior-Design-Team-11/STM32/tree/bench-diagnostics-dec02/bench) · [Progress and requirements](https://github.com/Senior-Design-Team-11/STM32/blob/bench-diagnostics-dec02/PROGRESS.md)

## Pilot firmware: pilot-tone test (`Src/main.c`)

Toggles the ADG902 RF switch (SW_CTRL, PB3) at **2133 Hz, 1/3 duty**, forever, so the
scanner sees the tag's backscatter as a 2.13 kHz tone. The red LED (PA9) blinks
briefly once a second to show it's running. No downlink or ID yet.

## Build (Mac)

    ./build.sh          # -> build/tag_pilot.hex (.elf, .bin)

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
