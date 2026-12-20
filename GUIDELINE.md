# Developer & Contributor Guidelines

This document defines the architecture boundaries, state machine rules, testing practices, AT Test Script conventions, and cross-platform standards for **AT Command Test (C++20)**.

---

## 1. Architecture & Layering Rules

The project is split into three strict layers:

| Layer | Location | Responsibility | Allowed Dependencies |
| :--- | :--- | :--- | :--- |
| **`atcore`** | `include/atcore/`, `src/core/` | Protocol logic, `boost-ext/sml` FSM engine, RX framer, parsers, MQTT 3.1.1 wire encoder, XML config, CSV logger, workflows, script runner | C++20 standard library + `boost-ext/sml` (private). **Zero OS or UI dependencies.** |
| **`atplatform`** | `include/atplatform/`, `src/platform/` | Serial port discovery & I/O (`Win32Serial.cpp`, `PosixSerial.cpp`), `SteadyClock`, `StdFileSystem` | `atcore` + OS APIs (`setupapi` on Windows, `Threads` / POSIX on Linux) |
| **`at_command_test`** | `src/ui/`, `src/main.cpp` | Dear ImGui + SDL2 + OpenGL3 desktop UI and headless `--script` CLI entry point | `atcore`, `atplatform`, `imgui_sdl2_gl3`, `SDL2`, `OpenGL` |

**Rules:**
- Never `#include <windows.h>`, `<termios.h>`, `<SDL.h>`, or `<imgui.h>` inside `include/atcore/` or `src/core/`.
- All external side effects inside `atcore` must go through the abstract interfaces in `include/atcore/Interfaces.hpp`:
  - `ISerialTransport`
  - `IClock`
  - `IFileSystem`
  - `ILogSink`
- Keep `src/ui/MainApp.cpp` thin: UI callbacks should only collect inputs and invoke `AtEngine` / `MqttSessionHandle` / `XmlConfig` APIs.

---

## 2. State Machine Development Guide (`boost-ext/sml` + `AtStep`)

`AtEngine` uses a **hybrid state machine**:
1. **`boost-ext/sml`** (`v1.1.11`, encapsulated inside `src/core/AtEngine.cpp` via PIMPL) owns the engine lifecycle FSM:
   - `st_idle`
   - `st_waiting_rx` (active command awaiting response/prompt/binary block with uniform ms deadline)
   - `st_delaying` (non-blocking retry wait or `DELAY <ms>` script step)
   - `st_interactive` (connected MQTT session awaiting queued Publish/Subscribe/KeepAlive/Poll)
   - Terminal states: `st_completed`, `st_failed`, `st_cancelled`
2. **`IWorkflow` / `AtStep`** layers composable modem flows and runtime-parsed AT Test Scripts on top of the engine.

**When adding or modifying a workflow (`src/core/Workflows.cpp`):**
- **Compose `DeviceInit`**: Reuse `build_device_init_steps(opts, "<next_step_id>")` instead of duplicating `AT -> ATE0 -> CGSN -> ATI -> CPIN? -> CIMI -> ICCID -> CSQ -> CPSI?`.
- **Always use milliseconds**: Every `AtStep::timeout_ms` and `delay_ms` is in milliseconds. Never compare seconds against milliseconds.
- **Wait for final `OK` on multi-line query commands**: Modems reply with e.g. `+CMGF: 1\r\nOK\r\n`. Record the parsed value and transition only when `OK` arrives (otherwise the stale `OK` immediately triggers the next step).
- **Set `expect_prompt = true`** on any step expecting `>` without a trailing newline (e.g., `AT+CMGS`, `AT+CIPSEND`, `AT+CCERTDOWN`).
- **Handle timeouts explicitly**: Every `st_waiting_rx` step is automatically guarded by `AtEngine::handle_waiting_tick()`. Supply `on_timeout` only when you want retry/jump behavior instead of failing.
- **Thread safety**: Background serial RX threads only call `AtEngine::on_serial_rx()` (mutex-protected enqueue). All step transitions, framing, and `on_rx` callbacks execute strictly on the `tick()` thread.

---

## 3. Testing & TDD Guidelines

- **Test-First**: For any new parser, packet encoder, workflow, or script directive, write GoogleTest unit tests in `tests/` before or alongside implementation.
- **Use deterministic fakes** from `tests/fakes/`:
  - `MockSerialTransport`: records TX frames/bytes and injects scripted RX chunks.
  - `FakeClock`: advances simulated time via `clock.advance(ms)`. **Never use `std::this_thread::sleep_for` in unit tests.**
  - `InMemoryFileSystem`: tests `config.xml`, `sim_imei.csv`, and TLS PEM cert reads without touching disk.
  - `RecordingLogSink`: asserts console output levels and text.
- **Wire RX callback explicitly** when testing `AtEngine` with `MockSerialTransport`:
  ```cpp
  serial.set_rx_callback([&](const uint8_t* d, size_t n) { engine.on_serial_rx(d, n); });
  ```
- **Zero warnings policy**: All targets compile with `-Wall -Wextra -Wpedantic -Wno-missing-field-initializers` (GCC/Clang) or `/W4` (MSVC). Keep builds warning-free.
- **Verification commands**:
  - Windows: `cmake --build --preset windows-mingw` and `ctest --preset windows-mingw --output-on-failure`
  - Linux: `cmake --build --preset linux-gcc` and `ctest --preset linux-gcc --output-on-failure`

---

## 4. AT Test Script Authoring Guideline

The recommended format is **YAML** (`.yaml`), which supports shared `defaults:`, clean single-quoted regexes, inline/block lists, and readable `steps:`. *(Legacy `STEP`/`SEND` and 1-line `CMD => EXPECT` scripts remain supported.)*

### YAML Structure
Use `include:` to inherit steps from a base script (such as `01_UNIVERSAL_3GPP_INFO.yaml`):
```yaml
name: Example Vendor Check
include: 01_UNIVERSAL_3GPP_INFO.yaml
defaults:
  timeout: 2000        # default ms timeout
  on_fail: continue    # stop | continue
  expect_ok: true      # auto-append "OK" expectation to non-delay steps

steps:
  - name: Check Signal
    send: AT+CSQ
    regex: '\+CSQ:\s*(\d+),(\d+)'
    fail: ['+CSQ: 99', 'ERROR']
    timeout: 3000
    print: 'RSSI=$1, BER=$2'

  - name: Prompt Step (disable auto OK)
    send: 'AT+CMGS="0988888888"'
    expect:
      - '>'
    expect_ok: false

  - name: Pause
    delay: 500
```

### YAML Step Keys
| Key | Type | Description |
| :--- | :--- | :--- |
| `name` | string | Display name in results table and report |
| `send` | string | AT command (auto-appends `\r\n` if no `\r`, `\n`, or `\x1A` is present) |
| `delay` | int (ms) | Non-blocking pause step (no TX) |
| `expect` | string or list | Substring(s) that must match (all must match) |
| `regex` | string or list | `std::regex` pattern(s); prefer single quotes `'...'` so backslashes stay literal |
| `fail` | string or list | Immediate failure token(s) (e.g., `ERROR`, `+CMS ERROR:`, `+CSQ: 99`) |
| `timeout` | int (ms) | Overrides `defaults.timeout` |
| `on_fail` | `stop` \| `continue` | Overrides `defaults.on_fail` |
| `expect_ok` | bool | Overrides `defaults.expect_ok` (default `true`) |
| `print` | string or list | Template(s) printed on step pass |

### Escape Sequences & Print Template Variables
- **Escapes in `send`**: `\r`, `\n`, `\\`, `\xHH` (e.g., `\x1A` for Ctrl+Z).
- **Template variables in `print`**:
  - `$0`: Full regex match
  - `$1`..`$9`: Regex capture groups
  - `$LAST`: Last meaningful response line (prefers non-`OK` data line)
  - `$STEP`: Step name
  - `$STATUS`: Step status (`PASS`, `FAIL`, `TIMEOUT`, `SKIPPED`)

See [examples/modem_check.yaml](examples/modem_check.yaml) and [scripts/](scripts/) for full examples.

---

## 5. Cross-Platform Coding Conventions

- **Standard**: C++20 (`CMAKE_CXX_STANDARD 20`, `CMAKE_CXX_EXTENSIONS OFF`).
- **Headers**: Use `#pragma once` and include paths relative to `include/` (e.g. `#include "atcore/AtEngine.hpp"`).
- **SDL2 entry point**: Guard `#define SDL_MAIN_HANDLED` with `#ifndef SDL_MAIN_HANDLED` before `#include <SDL.h>` so both GCC/MinGW and Linux builds avoid macro redefinition warnings and keep standard `int main(int argc, char** argv)`.
- **Platform guards**: Keep Windows code inside `#ifdef _WIN32` (`src/platform/Win32Serial.cpp`) and POSIX code inside `#ifndef _WIN32` (`src/platform/PosixSerial.cpp`).
