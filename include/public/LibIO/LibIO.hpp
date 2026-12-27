#pragma once


#include "LibIO/MouseControls.hpp"
#include "LibIO/KeyboardControls.hpp"
#include "LibIO/ClipboardControls.hpp"
#include "LibIO/MonitorControls.hpp"

using LibIO::Mouse::MouseControls;
using LibIO::Keyboard::KeyboardControls;
using LibIO::Clipboard::ClipboardControls;
using LibIO::Monitor::MonitorControls;

namespace LibIO {
    LIBIO_API MouseControls *GetMouseControls();
    LIBIO_API KeyboardControls  *GetKeyboardControls();
    LIBIO_API ClipboardControls  *GetClipboardControls();
    LIBIO_API MonitorControls   *GetMonitorControls();
}