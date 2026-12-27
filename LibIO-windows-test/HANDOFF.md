# LibIO Monitor — Win32 backend testing handoff

> **Prompt for Hermes (future-me).** Read this when Johnny is on Windows and
> wants to resume LibIO monitor-backend testing. Then walk him through build +
> test, interpret the output, and fix anything that breaks.

---

## Context

- **Project:** `/home/johnny/CLionProjects/sparklebeat/libs/LibIO` (git submodule of `sparklebeat`)
- **Branch:** `monitor_support` — all monitor work is **uncommitted** (no commits above master yet)
- **Goal:** A cross-platform monitor-enumeration API (`MonitorControls::GetMonitors()`) with the
  same `MonitorInfo` shape on Wayland, X11, and Win32.

## Status (as of handoff)

| Backend | File(s) | Status |
|---|---|---|
| **Wayland** | `src/monitor/backends/Wayland.{hpp,cpp}` | ✅ DONE + tested live on Hyprland; user confirmed it works in his own project |
| **X11** | `src/monitor/backends/X11.{hpp,cpp}` | ✅ DONE + tested on XWayland `:0` (output matches Wayland near-exactly) |
| **Win32** | `src/monitor/backends/Win32.{hpp,cpp}` | ✅ **COMPILED + TESTED** on Windows (VS 2022, x64) — one bug fixed, output verified; see "Windows test result" |

Factory dispatch in `src/LibIO.cpp` → `GetMonitorControls()` already has all three branches
(`WAYLAND_MONITOR` → Wayland, `X11_MONITOR` → X11, `WINDOWS_MONITOR` → Win32, else `nullptr`),
plus the matching `#include` block. CMakeLists `WINDOWS_MONITOR` block already references
`src/monitor/backends/Win32.{hpp,cpp}` — creating the files was the only missing piece.

## What to do on Windows (resume)

1. Ask Johnny which build path he's using (standalone LibIO, or his `sparklebeat` project).
2. Build with `WINDOWS_MONITOR=ON` (see commands below).
3. Compile + run `monitor_test.cpp` (copy in this folder).
4. Compare output against the **Expected output** section. If monitors are missing, refresh
   is 0, or it crashes — that's the bug to fix. Likely trouble spots, in order:
   - **Link error** on `EnumDisplayMonitors`/`GetMonitorInfo`/`EnumDisplaySettingsEx` →
     add `user32` to `target_link_libraries` (check `CMakeLists.txt` / `cmake/` for the Win32
     link libs; the mouse/keyboard backends already use user32 functions, so it's probably linked).
   - **Compile error** on `MonitorEnumProc` (static member + `CALLBACK` convention) → if the
     member-function pointer won't convert, move the callback to a file-local free function
     inside an anonymous namespace and pass that instead.
   - **`MONITORINFOEX` field access** → it's a *flat* superset of `MONITORINFO` (confirmed via
     MS docs): `mi.cbSize`, `mi.rcMonitor`, `mi.szDevice` all work directly. The
     `reinterpret_cast<MONITORINFO*>(&mi)` for `GetMonitorInfo` is required in C++ (no implicit
     conversion) and is layout-safe.
   - **ANSI vs Unicode:** the project does **not** define `UNICODE` anywhere (checked CMakeLists +
     cmake/ + parent) → `TCHAR=CHAR`, so `mi.szDevice` is `CHAR[32]` and `info.name = mi.szDevice`
     is a valid `std::string` assign. If Johnny's Windows build *does* define UNICODE, switch to
     `WideCharToMultiByte(CP_UTF8, ...)` for the name.

## Build commands (Windows)

**Standalone LibIO** (from `libs/LibIO/`), all five `WINDOWS_*` options on so the
per-category validation blocks pass:

```bat
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release ^
  -DWINDOWS_PLATFORM=ON -DWINDOWS_MOUSE=ON -DWINDOWS_KEYBOARD=ON ^
  -DWINDOWS_CLIPBOARD=ON -DWINDOWS_MONITOR=ON
cmake --build build --config Release
```

**Via the `sparklebeat` parent project:** the WIN32 branch currently sets
`WINDOWS_SCREENSHOTS/CLIPBOARD/KEYBOARD/MOUSE/PLATFORM ON` but **not** `WINDOWS_MONITOR`.
To get the monitor API in Johnny's project, add `set(WINDOWS_MONITOR ON)` to the parent
`CMakeLists.txt` WIN32 branch (the UNIX branch already does `set(WAYLAND_MONITOR ON)`).
Offer to make this edit — don't do it unprompted.

## Test commands

`monitor_test.cpp` (copy in this folder) calls `LibIO::GetMonitorControls()` and prints each
monitor. Compile against the built lib:

**MSVC:**
```bat
cl /std:c++20 /I include\public monitor_test.cpp /link /LIBPATH:build\Release LibIO.lib
monitor_test.exe
```

**MinGW / g++:**
```bat
g++ -std=c++20 monitor_test.cpp -Iinclude/public -Lbuild -lLibIO -o monitor_test.exe
monitor_test.exe
```

## Expected output

For a typical 2-monitor Windows setup (e.g. a laptop panel + an external monitor):

```
Monitors found: 2
[0] name='\\.\DISPLAY1' desc=''
     pos=(0, 0)  size=1920x1080  refresh=60Hz  scale=1  transform=0
[1] name='\\.\DISPLAY2' desc=''
     pos=(1920, 0)  size=1920x1080  refresh=60Hz  scale=1  transform=0
```

- `name` = the Win32 device name (`\\.\DISPLAY1`, `\\.\DISPLAY2`, …) — **not** a friendly
  connector name like Wayland's `DP-5`. This is expected (Win32's `GetMonitorInfo` only
  exposes `szDevice`).
- `desc` = empty (Win32 has no description string; documented in `MonitorControls.hpp`).
- `scale` = 1, `transform` = 0 (Win32's `EnumDisplayMonitors`/`GetMonitorInfo` don't expose
  DPI-scaling or rotation; documented). If Johnny wants real DPI scale, that needs
  `GetDpiForMonitor` (shcore.lib, Win 8.1+) — a follow-up, not in this backend.
- `refresh` = current Hz via `EnumDisplaySettingsEx(..., ENUM_CURRENT_SETTINGS, ...)` →
  `dmDisplayFrequency`. Should be a plausible number (59/60/120/144…). If it's 0, the
  `EnumDisplaySettingsEx` call failed (device-name mismatch?) — investigate.
- Order of monitors is **not guaranteed** (Win32 `EnumDisplayMonitors` order is undefined) —
  this is documented in `MonitorControls.hpp` ("De volgorde is niet gegarandeerd"). Don't
  treat index 0 as "primary" or "the (0,0) monitor".

## Windows test result — compiled + run on Windows (2026-12-27)

Built standalone LibIO with the **Visual Studio 2022 generator** (`-G "Visual Studio 17
2022" -A x64`) and all five `WINDOWS_*` options on; `cmake --build build --config
Release` produced `build/Release/LibIO.dll` + `LibIO.lib`. `monitor_test.cpp` was then
compiled against that import lib and run — exit 0.

**The one bug that broke the build (now fixed):** `src/monitor/backends/Win32.cpp`,
`MonitorEnumProc`. `LPARAM` is an *integer* (`intptr_t`) on x64, not a pointer, so
`static_cast<std::vector<MonitorInfo>*>(lParam)` is ill-formed (integer→pointer requires
`reinterpret_cast`). Fixed to `reinterpret_cast`, mirroring the
`reinterpret_cast<LPARAM>(&result)` at the `EnumDisplayMonitors` call site.

**The other predicted trouble spots did NOT occur:** no `user32` link error (MSVC links
user32 via its default library set); `MonitorEnumProc` as a static member with `CALLBACK`
compiled fine (no anon-namespace workaround); the `MONITORINFOEX` flat-superset +
`reinterpret_cast<MONITORINFO*>` worked as written; and with no `UNICODE` defined,
`mi.szDevice` is `CHAR[32]` so the `std::string` assign is valid.

**Actual output** (ultrawide + a portrait monitor offset upward):

```
Monitors found: 2
[0] name='\\.\DISPLAY1' desc=''
     pos=(0, 0)  size=3440x1440  refresh=175Hz  scale=1  transform=0
[1] name='\\.\DISPLAY5' desc=''
     pos=(3440, -758)  size=1440x2560  refresh=60Hz  scale=1  transform=0
```

Matches the expected shape: Win32 device names (not connector names), empty `desc`,
`scale=1` / `transform=0`, non-zero `refresh` (so `EnumDisplaySettingsEx` worked). The
**negative y** on monitor[1] is correct Win32 behaviour — see the corrected "position
origin" divergence note below.

## Known cross-backend divergences (already documented, not bugs)

- **description:** Wayland fills it (compositor provides make/model); X11 + Win32 leave it empty.
- **scale:** Wayland fills it (`wl_output.scale`); X11 + Win32 default to 1.
- **transform:** Wayland fills it (`wl_output_transform`); X11 maps CRTC rotation (works on
  XWayland — confirmed `transform=3` for a 270°-rotated output); Win32 defaults to 0.
- **name:** Wayland/X11 use connector names (`DP-5`, `HDMI-A-1`); Win32 uses device names
  (`\\.\DISPLAY1`).
- **position origin:** Wayland uses the compositor global space (can have negative y, e.g.
  `(3440, -760)`). **Win32 does NOT normalize either** — `GetMonitorInfo` returns raw
  virtual-desktop coordinates, which can be negative (confirmed on the Windows test: a
  portrait monitor offset upward came back at `(3440, -758)`). X11/XWayland normalize to
  positive screen space. *(The earlier "Win32 normalizes to positive" note was wrong —
  corrected after the Windows test.)*

## Reference: X11 test output (for comparison, already verified)

```
Monitors found: 2
[0] name='DP-5'      pos=(0, 0)     size=3440x1440  refresh=59Hz  scale=1  transform=0
[1] name='HDMI-A-1'  pos=(3440, 0)  size=2560x1440  refresh=59Hz  scale=1  transform=3
```

## Open follow-ups (not blocking Windows test)

- **`isPrimary` field** (option A from an earlier discussion): X11 (`XRRMonitorInfo.primary`)
  and Win32 (`MONITORINFOF_PRIMARY` in `dwFlags`) can populate it; Wayland can't (protocol
  has no primary flag → would be `false` + documented). Not added yet — Johnny didn't pick
  an option. If he wants reliable "which is the main monitor", this is the fix (vs. trusting
  index 0 or a (0,0) hit-test, neither of which is guaranteed).
- **Win32 DPI scale:** `GetDpiForMonitor` (shcore.lib) would fill `scale` properly. Follow-up.
- **Parent WIN32 branch:** add `set(WINDOWS_MONITOR ON)` so Johnny's project gets the API
  out-of-the-box (offer, don't force).

---

*This file lives outside the git project (per Johnny's request). The actual backend code is
in `libs/LibIO/src/monitor/backends/Win32.{hpp,cpp}` (uncommitted, branch `monitor_support`).*