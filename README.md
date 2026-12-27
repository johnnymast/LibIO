<div align="center">

<img src="assets/logo.png" height="300" alt="banner">

![C++17+](https://img.shields.io/badge/C++-17%2B-blue.svg)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build](https://github.com/johnnymast/IO/actions/workflows/build.yml/badge.svg)](https://github.com/johnnymast/IO/actions/workflows/build.yml)
</div>
# LibIO

A cross-platform library to control input devices and inspect displays: keyboard, mouse, clipboard, and monitor enumeration, on Windows and Linux environments.

- Windows: keyboard, mouse, and clipboard via native Win32 APIs; monitor enumeration via the Win32 display API.
- Linux (X11): keyboard, mouse, and clipboard via X11/XTest; monitor enumeration via X11/XRandR.
- Linux (Wayland): keyboard, mouse, and clipboard on wlroots-based compositors; monitor enumeration via the `wl_output` protocol.

This library is designed to be used by C++17/20 projects. It is organized to integrate with the libtest solution in this repository, and it is intended to be built with CMake.
   
## Features

- Keyboard control:
  - Press keys by name or character
  - Support for modifiers (Ctrl, Shift, Alt, etc.)
  - Support for special keys (Enter, Escape, Backspace, arrows, etc.)
- Mouse control:
  - Move cursor
  - Click (left, right)
  - Scroll wheel
  - Move and click in a single operation
- Clipboard control:
  - Read and write the system clipboard
  - Backends for Windows, X11, and wlroots-based Wayland compositors
- Monitor enumeration:
  - `MonitorControls::GetMonitors()` returns every display the platform advertises
  - Each `MonitorInfo` carries output name, description, position, size, refresh rate (Hz), scale factor, and transform
  - One unified shape across Windows (Win32), Linux X11 (XRandR), and Linux Wayland (`wl_output`)
  - Order is not guaranteed; an empty list means no display is available
- Platform abstractions:
  - Windows (Win32), Linux X11, and Linux Wayland / wlroots implementations
  - Backends are selected at build time via CMake options (see Build and Usage)
- Lightweight and header-friendly usage patterns
- Simple build via CMake

## Build and Usage

- Prerequisites
  - A C++ toolchain (GCC/Clang/MSVC)
  - CMake
  - For Linux X11: X11 development libraries (Xlib, XTest, XRandR)
  - For Linux Wayland: a Wayland client library / scanner (for the `wl_output` monitor backend)

- Build options (CMake)
  LibIO is configured through platform and feature switches. Enable at least one platform and one backend per feature you need:
  - Platform: `WINDOWS_PLATFORM`, `X11_PLATFORM`, `WLROOTS_PLATFORM`, `WAYLAND_PLATFORM`
  - Keyboard: `WINDOWS_KEYBOARD`, `X11_KEYBOARD`, `WLROOTS_KEYBOARD`
  - Mouse: `WINDOWS_MOUSE`, `X11_MOUSE`, `WLROOTS_MOUSE`
  - Clipboard: `WINDOWS_CLIPBOARD`, `X11_CLIPBOARD`, `WLROOTS_CLIPBOARD`
  - Monitor: `WINDOWS_MONITOR`, `X11_MONITOR`, `WAYLAND_MONITOR`

  For example, a full-featured Windows build:
  `cmake -S . -B build -DWINDOWS_PLATFORM=ON -DWINDOWS_KEYBOARD=ON -DWINDOWS_MOUSE=ON -DWINDOWS_CLIPBOARD=ON -DWINDOWS_MONITOR=ON`
  followed by `cmake --build build --config Release`.

- Typical build steps (from repository root)
  - cd build
  - cmake ..
  - make -j

- Integration
  - Include headers from LibIO in your own project
  - Link against the generated library target (as defined by the repository’s CMake setup)

For a full Windows build walkthrough (CLion + Visual Studio 2022 + MSVC), see [`Windows.md`](Windows.md).

Note: This readme focuses on the libio component and its use within the repository context. If you need example usage code, I can provide minimal sample snippets for Windows and Linux.

## Arch Linux installation

Arch Linux users can install the necessary system dependencies and build libio with the following steps.

1) Install required system packages
- Install base development tools and X11 libraries:
  - sudo pacman -Syu --needed base-devel cmake
  - sudo pacman -S libx11 libxtst

2) Clone or fetch the project sources
- git clone <repository-url> libio
- cd libio

3) Build the library
- mkdir -p build
- cd build
- cmake ..
- make -j

Tips:
- Ensure your system has a working X11 session when building for Linux.
- If you’re building in a CI environment, you may need an X11 server or a virtual framebuffer depending on the test strategy.

## Architecture and design notes

- Cross-platform abstractions separate high-level logic from platform-specific implementations.
- Keyboard, mouse, and clipboard use Win32 (Windows), X11/XTest (Linux X11), and wlroots (wlroots-based Wayland compositors) backends.
- Monitor enumeration uses a dedicated backend per platform: Win32 display APIs (Windows), XRandR (Linux X11), and the `wl_output` protocol (Linux Wayland), all feeding the same `MonitorInfo` shape.
- Static configuration (maps of key codes and special characters) is used to translate human-friendly key names into platform-specific representations.

## License

MIT License

Copyright (c) 2025

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## Author

- LibIO project maintainers
- Contributions welcome

If you’d like to customize the author line or add individual contributors, let me know and I can adjust the header accordingly.