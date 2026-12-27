#pragma once

#include "LibIO/MonitorControls.hpp"

#ifdef WINDOWS_MONITOR

#include <windows.h>
#include <cstdint>
#include <vector>

namespace LibIO::Monitor::Backends {

    class Win32 final : public MonitorControls {
    public:
        static MonitorControls &getInstance();
        ~Win32() override = default;

        std::vector<MonitorInfo> GetMonitors() override;

    private:
        Win32() = default;

        // EnumDisplayMonitors-callback. Verzamelt per monitor een MonitorInfo
        // in de vector achter lParam.
        static BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdc, LPRECT lprc, LPARAM lParam);
    };
}

#endif //WINDOWS_MONITOR