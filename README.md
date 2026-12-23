# stm32f103-demos

STM32F103 simple demos for learning, including blink, uart, adc and other peripheral examples.

Toolchain used here is **STM32CubeMX + arm-none-eabi-gcc + GNU Make**, edited in VS Code and debugged with SEGGER Ozone. No STM32CubeCLT, no ST VS Code extensions.

## Contents

| Demo | MCU | What it does |
| --- | --- | --- |
| [Blink](Blink/) | STM32F103C8T6 (Blue Pill) | Toggles the on-board LED on PC13 at 1 Hz |

## PC tools

| Tool | What it does |
| --- | --- |
| [tools/canbench](tools/canbench/) | Python CLI to send and watch CAN frames over a CANable in slcan mode |

## Build

Requirements:

- Arm GNU Toolchain 14.2.1 (`arm-none-eabi-gcc`), `make` in `PATH`
- Generated with STM32CubeMX 6.19, `ProjectManager.TargetToolchain = Makefile`

```sh
cd Blink
make clean
make -j8        # -> build/Blink.elf, .hex, .bin
```

Open the folder in VS Code and press `Ctrl+Shift+B` for the same thing (`tasks.json` drives `make`, so the toolchain can live anywhere as long as it is in `PATH`).

`c_cpp_properties.json` points `compilerPath` at an absolute path — adjust it to your own toolchain location for IntelliSense.

## Debug

Use SEGGER Ozone with a J-Link, open the generated `.jdebug` and make sure `File.Open` points at `build/Blink.elf`. The chip needs `SYS -> Debug = Serial Wire`, otherwise SWD is unavailable.

## Note when regenerating with CubeMX

CubeMX 6.19 emits two defects in the Makefile for STM32F1 that break the build. After every `GENERATE CODE`, fix them:

1. `C_SOURCES` and `ASM_SOURCES` list `Core/Src/*.c` and `startup_*.s` twice — the link fails with `multiple definition of _stat`.
2. `clean` uses the Linux `rm -fR $(BUILD_DIR)` — replace with `cmd /c if exist $(BUILD_DIR) rd /s /q $(BUILD_DIR)` on Windows.

## License

MIT