#include "Win32.hpp"

#ifdef WINDOWS_MONITOR

#include <windows.h>
#include <vector>

namespace LibIO::Monitor::Backends {

    MonitorControls &Win32::getInstance() {
        static Win32 instance;
        return instance;
    }

    BOOL CALLBACK Win32::MonitorEnumProc(HMONITOR hMonitor, HDC, LPRECT, LPARAM lParam) {
        // LPARAM is een integer (intptr_t), niet een pointer: integer->pointer
        // mag niet met static_cast, dus reinterpret_cast (spiegelt de
        // reinterpret_cast<LPARAM>(&result) bij de EnumDisplayMonitors-aanroep).
        auto *result = reinterpret_cast<std::vector<MonitorInfo> *>(lParam);

        // MONITORINFOEX is een flat superset van MONITORINFO (bevestigd via
        // MS-docs): cbSize, rcMonitor, rcWork, dwFlags, szDevice. GetMonitorInfo
        // accepteert een MONITORINFO*; we casten omdat MONITORINFOEX* in C++ niet
        // impliciet converteert (de eerste sizeof(MONITORINFO) bytes zijn wel
        // layout-compatibel).
        MONITORINFOEX mi;
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfo(hMonitor, reinterpret_cast<MONITORINFO *>(&mi)))
            return TRUE; // voortzetten met enumeration bij een fout

        MonitorInfo info;
        info.name = mi.szDevice; // bv. "\\.\DISPLAY1"
        // Win32 heeft geen monitor-description-string (in tegenstelling tot
        // wl_output.description). Laat leeg.
        info.description.clear();
        info.x = mi.rcMonitor.left;
        info.y = mi.rcMonitor.top;
        info.width = mi.rcMonitor.right - mi.rcMonitor.left;
        info.height = mi.rcMonitor.bottom - mi.rcMonitor.top;

        // Refresh rate via de current display settings van dit device.
        // EnumDisplaySettingsEx + ENUM_CURRENT_SETTINGS geeft dmDisplayFrequency (Hz).
        info.refreshHz = 0;
        DEVMODE dm;
        ZeroMemory(&dm, sizeof(dm));
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsEx(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm, 0)) {
            info.refreshHz = static_cast<int32_t>(dm.dmDisplayFrequency);
        }

        // Win32 heeft geen per-output scaling/transform equivalent in de
        // EnumDisplayMonitors/GetMonitorInfo API (DPI-scaling zit in
        // GetDpiForMonitor/shcore.lib en rotatie wordt niet blootgesteld).
        // Defaults, gedocumenteerd in MonitorControls.hpp.
        info.scale = 1;
        info.transform = 0;

        result->push_back(std::move(info));
        return TRUE; // voortzetten met enumeration
    }

    std::vector<MonitorInfo> Win32::GetMonitors() {
        std::vector<MonitorInfo> result;
        EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&result));
        return result;
    }
}

#endif //WINDOWS_MONITOR