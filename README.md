# AT Command Test v2.0 (C++20 Cross-Platform)

Cross-platform **AT Command Test** tool written in **C++20**, **CMake**, **boost-ext/sml**, **Dear ImGui + SDL2 + OpenGL3**, and **GoogleTest**. Runs natively on **Windows** and **Linux**.

For architecture rules, state machine extension steps, testing conventions, and full script authoring documentation, see [GUIDELINE.md](GUIDELINE.md).

---

## Features

- **Connection Bar**: Serial port enumeration (auto-selects ports containing `" AT "`), baud rates (`9600`, `57600`, `115200`, `921600`), Connect/Disconnect, Stop active task.
- **6 Streamlined Light-Mode GUI Tabs** (bold tab headers, matte native light theme, Per-Monitor DPI v2 crisp fonts, resizable splitter, fixed bottom status bar):
  1. **Scripts & Info** (default): Auto-loads the 5 bundled module **YAML** test suites (`scripts/*.yaml`), Load/Save/Run/Stop, Print Report, live results table, and Export `.txt` / `.csv`.
  2. **Quick AT**: One-click button grids for the most useful commands (Common, **SIMCOM**, **Quectel**, **LYNQ**) with hover tooltips showing each exact AT command.
  3. **Commands**: Expanded preferred AT command catalog + compact scrollable 14-slot Saved Commands (`config.xml`) sized for small windows.
  4. **SMS & Call**: Full SMS workflow (auto phone sanitization, `CMGF` check, `>` prompt handling, Ctrl+Z submit) and Voice Call (`ATD`, `ATA`, `AT+CHUP`).
  5. **MQTT / MQTTS**: Plain AT-MQTT, raw **TCP-MQTT** (built-in MQTT 3.1.1 wire encoder), and **MQTTS** (auth modes 0/1/2 with PEM cert upload), Will parameters, Keep Alive, Publish/Subscribe.
  6. **About**: Version and product info (`linhkienthuduc.com | tdlogy.com`).
- **Color-Coded Console**: TX (blue), RX (green), Highlight/Script Output (amber), Error (red), System (gray); Clear, Copy All, Auto-scroll, and Timestamps toggles.
- **Status Bar**: Connection state, detected manufacturer & model, active `boost-ext/sml` FSM state, workflow name, and current step ID.
- **Headless CLI Mode**: Run `.atscript` files directly in a terminal for factory testing or CI.

---

## Architecture

| Component | Path | Description |
| :--- | :--- | :--- |
| **`atcore`** | `include/atcore/`, `src/core/` | Pure C++20 static library (zero OS/UI deps): `boost-ext/sml` `AtEngine`, `RxFramer`, AT parsers, MQTT 3.1.1 encoder, XML config, composable workflows, and `ScriptRunner`. |
| **`atplatform`** | `include/atplatform/`, `src/platform/` | Native Win32 (`SetupAPI` + `\\.\COMx`) and Linux/POSIX (`/sys/class/tty` + `termios`/`poll`) HAL, plus `SteadyClock` and `StdFileSystem`. |
| **`at_command_test`** | `src/ui/`, `src/main.cpp` | Dear ImGui + SDL2 + OpenGL3 desktop GUI + headless `--script` CLI runner. |
| **`atcore_tests`** | `tests/` | GoogleTest suite (41 tests, including validation of all 5 bundled `.yaml` module scripts and YAML execution) using `MockSerialTransport`, `FakeClock`, and `InMemoryFileSystem`. |

External libraries (`boost-ext/sml`, `googletest`, `imgui`) are fetched automatically via CMake `FetchContent`.

---

## Build & Test

### Windows (MinGW64 + Ninja)
```powershell
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw --output-on-failure
```
On Windows MinGW64, required runtime DLLs (`SDL2.dll`, `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, `libwinpthread-1.dll`) are automatically copied alongside `AT_Command_Test.exe` and `atcore_tests.exe`, so you can run the executable directly:
```powershell
.\build\windows-mingw\AT_Command_Test.exe
```

### Linux (GCC/Clang + Ninja)
Install dependencies (Ubuntu/Debian):
```bash
sudo apt install build-essential cmake ninja-build libsdl2-dev libgl1-mesa-dev
```
Configure, build, and test:
```bash
cmake --preset linux-gcc
cmake --build --preset linux-gcc
ctest --preset linux-gcc --output-on-failure
```
If serial ports under `/dev/ttyUSB*` or `/dev/ttyACM*` report permission denied:
```bash
sudo usermod -aG dialout $USER
# log out and back in for group change to take effect
```

### Headless Unit-Tests-Only Build
```bash
cmake --preset tests-only
cmake --build --preset tests-only
ctest --preset tests-only --output-on-failure
```

---

## Release Builds & CI/CD

### Local Release Script (Windows & Linux via Docker)
```powershell
# Windows (.zip) + Linux (.tar.gz via Docker) + SHA256SUMS.txt
.\release\build_release.ps1 -Target All -Version 2.0.0

# Windows only
.\release\build_release.ps1 -Target Windows -Version 2.0.0

# Linux only (requires Docker Desktop running)
.\release\build_release.ps1 -Target Linux -Version 2.0.0
```
Outputs are written to `dist/`:
- `dist/ATCommandTest-v2.0.0-windows-x64.zip`
- `dist/ATCommandTest-v2.0.0-linux-x86_64.tar.gz`
- `dist/SHA256SUMS.txt`

On a native Linux machine, you can also run:
```bash
VERSION=2.0.0 bash release/build_linux.sh
```

### GitHub Actions CI/CD
[.github/workflows/ci-release.yml](.github/workflows/ci-release.yml) automatically builds and runs all unit tests on both **Ubuntu 22.04** and **Windows (MSYS2 UCRT64)** on every push/PR. Pushing a tag matching `v*` (e.g. `git tag v2.0.0 && git push origin v2.0.0`) automatically publishes a GitHub Release with both archives and `SHA256SUMS.txt`.

---

## CLI Headless Test Script Mode

```powershell
# Windows
.\build\windows-mingw\AT_Command_Test.exe --port COM8 --baud 115200 --script scripts\02_SIMCOM_A76XX_INFO.yaml

# Linux
./build/linux-gcc/AT_Command_Test --port /dev/ttyUSB2 --baud 115200 --script scripts/02_SIMCOM_A76XX_INFO.yaml
```
- `--help` / `-h`: Print CLI usage.
- Exit code `0`: All script steps passed.
- Exit code `1`: Parse error, serial open failure, or any step failed/timed out.

---

## AT Test Script Format (YAML)

```yaml
name: Quick Modem Check
defaults:
  timeout: 2000
  on_fail: continue
  expect_ok: true

steps:
  - name: Alive
    send: AT
    on_fail: stop

  - name: SIM Ready
    send: AT+CPIN?
    expect: '+CPIN: READY'
    timeout: 3000
    print: 'SIM: $LAST'

  - name: Signal Quality
    send: AT+CSQ
    regex: '\+CSQ:\s*(\d+),(\d+)'
    fail: '+CSQ: 99'
    timeout: 3000
    print: 'RSSI=$1, BER=$2'

  - name: Pause
    delay: 500
```

*(Legacy `STEP`/`SEND` and 1-line `AT => OK` formats remain supported for backward compatibility.)*

## Bundled Module Test Scripts (`scripts/`)

All vendor scripts **inherit** the 23-command base suite via `include: 01_UNIVERSAL_3GPP_INFO.yaml` and only add vendor-specific commands:

1. [01_UNIVERSAL_3GPP_INFO.yaml](scripts/01_UNIVERSAL_3GPP_INFO.yaml) — Base 3GPP TS 27.007 health check (23 steps: `AT`, `ATE0`, `CMEE=2`, `ATI`, `CGMI/MM/MR`, `CGSN`, `CPIN?`, `CIMI`, `CSQ`, `CESQ`, `CREG?`, `CGREG?`, `CEREG?`, `COPS?`, `CGATT?`, `CGDCONT?`, `CGACT?`, `CGPADDR`, `CCLK?`, `CBC`, `CFUN?`)
2. [02_SIMCOM_A76XX_INFO.yaml](scripts/02_SIMCOM_A76XX_INFO.yaml) — Base + SIMCOM A76XX (`CICCID`, `CPSI?`, `CNMP?`)
3. [03_SIMCOM_SIM7600_INFO.yaml](scripts/03_SIMCOM_SIM7600_INFO.yaml) — Base + SIMCOM SIM7600 (`CICCID`, `CPSI?`, `CNSMOD?`, `CNBP?`, `CGPS?`)
4. [04_QUECTEL_EC200U_EC20_INFO.yaml](scripts/04_QUECTEL_EC200U_EC20_INFO.yaml) — Base + Quectel EC200U / EC20 (`QGMR`, `QCCID`, `QCSQ`, `QNWINFO`, `QGPS?`)
5. [05_LYNQ_L511C_L501_INFO.yaml](scripts/05_LYNQ_L511C_L501_INFO.yaml) — Base + LYNQ L511C / L501 (`ICCID`, `CPSI?`, `CNMP?`, `CELLINFO`, `GTPOS=2`)

See [examples/modem_check.yaml](examples/modem_check.yaml) for a short sample and [GUIDELINE.md](GUIDELINE.md#4-at-test-script-authoring-guideline) for the complete reference.

---

## Data Files

- **`config.xml`** (auto-created next to working directory, compatible with legacy C# format):
  ```xml
  <?xml version="1.0" encoding="utf-8"?>
  <Configuration>
    <Serial>
      <Port>COM8</Port>
      <Baudrate>115200</Baudrate>
    </Serial>
    <Command>cmd1|cmd2|...|cmd14</Command>
  </Configuration>
  ```
- **`sim_imei.csv`** (appended during `Read All Info` / init workflows):
  ```csv
  Time, Module IMEI, SIM IMEI, SIM ICCID
  ```
