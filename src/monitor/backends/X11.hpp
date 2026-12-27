#pragma once

#include "LibIO/MonitorControls.hpp"

#ifdef X11_MONITOR

#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <cstdint>
#include <vector>

namespace LibIO::Monitor::Backends {

    class X11 final : public MonitorControls {
    public:
        static MonitorControls &getInstance();
        ~X11() override;

        std::vector<MonitorInfo> GetMonitors() override;

    private:
        X11();

        Display *display = nullptr;
    };
}

#endif //X11_MONITOR