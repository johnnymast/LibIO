#pragma once

#include "LibIO/MonitorControls.hpp"

#ifdef WAYLAND_MONITOR

#include <wayland-client.h>
#include <cstdint>
#include <vector>

namespace LibIO::Monitor::Backends {

    class Wayland final : public MonitorControls {
    public:
        static MonitorControls &getInstance();
        ~Wayland() override;

        std::vector<MonitorInfo> GetMonitors() override;

    private:
        Wayland();

        struct Mode {
            int32_t width = 0;
            int32_t height = 0;
            int32_t refresh = 0; // mHz, zoals door het protocol geleverd
            bool current = false;
        };

        struct Output {
            uint32_t globalName = 0;
            wl_output *output = nullptr;
            MonitorInfo info;
            std::vector<Mode> modes;
        };

        std::vector<Output> outputs;

        wl_display *display = nullptr;
        wl_registry *registry = nullptr;

        Output *FindByGlobal(uint32_t name);
        Output *FindByOutput(wl_output *output);

        static void registryHandler(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
        static void registryRemover(void *data, wl_registry *registry, uint32_t name);

        static void geometryHandler(void *data, wl_output *output, int32_t x, int32_t y, int32_t physicalWidth, int32_t physicalHeight, int32_t subpixel, const char *make, const char *model, int32_t transform);
        static void modeHandler(void *data, wl_output *output, uint32_t flags, int32_t width, int32_t height, int32_t refresh);
        static void doneHandler(void *data, wl_output *output);
        static void scaleHandler(void *data, wl_output *output, int32_t factor);
        static void nameHandler(void *data, wl_output *output, const char *name);
        static void descriptionHandler(void *data, wl_output *output, const char *description);
    };
}

#endif //WAYLAND_MONITOR