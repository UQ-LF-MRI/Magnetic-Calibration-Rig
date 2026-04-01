# J-Link Debugging Setup for MAGNETIC_RAKE

## Prerequisites

1. **J-Link Hardware** connected to STM32G474 via SWD (SWDIO, SWCLK, GND)
2. **J-Link Software Package** installed (includes GDB server)
   - Download from: https://www.segger.com/products/debug-probes/j-link/
   - Add `C:\Program Files\SEGGER\JLink` to PATH
3. **arm-none-eabi-gdb** (included with STM32CubeCLT or GNU Arm Toolchain)

## Launching Debug Session

### In VS Code:

1. **Press F5** or go to **Run → Start Debugging**
2. Select configuration:
   - **"STM32G474 via J-Link (CMake)"** — Builds, loads, runs to main, and stops
   - **"STM32G474 via J-Link (Attach)"** — Attaches to already-running firmware

### What happens:

1. **build-firmware** task automatically runs (CMake builds if needed)
2. J-Link GDB server launches on localhost:2331 (auto-started by debugger)
3. GDB connects and loads the ELF file onto the STM32G474
4. Execution halts at `main()` entry point
5. Set breakpoints and step through code

## Manual J-Link GDB Session

If you prefer command-line:

```bash
# Terminal 1: Start J-Link GDB server
JLinkGDBServer -device STM32G474RE -if SWD -speed 1000

# Terminal 2: Launch GDB client
arm-none-eabi-gdb firmware/build/Debug/firmware.elf
(gdb) target extended-remote :2331
(gdb) load
(gdb) monitor reset
(gdb) continue
```

## Configuration Details

| Setting | Value |
|---------|-------|
| GDB Server Port | 2331 (localhost) |
| J-Link Interface | SWD (Single Wire Debug) |
| Target Device | STM32G474RETx |
| Architecture | ARM Cortex-M4F |
| ELF File | `firmware/build/Debug/firmware.elf` |

## Troubleshooting

### "No executable found"
- Ensure firmware is built: `cd firmware && cmake --build build/Debug`

### "Target not halted"
- Check correct MCU selected in JLinkGDBServer
- Verify SWD connection (SWDIO, SWCLK, GND)
- Try: `monitor halt` in GDB

### Port 2331 in use
- Kill existing JLinkGDBServer: `taskkill /IM JLinkGDBServerCL.exe /F`
- Or use different port in launch.json (change `2331` to `2332`, etc.)

## Build Without Debugging

```bash
cd firmware
cmake --build build/Debug
```

## Clean Rebuild

In VS Code: Run **clean-build** task (Terminal → Run Task → clean-build)

Or manually:
```bash
cd firmware
Remove-Item -Recurse -Force build
cmake --preset Debug
cmake --build build/Debug
```
