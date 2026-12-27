#include "Wayland.hpp"

#ifdef WAYLAND_MONITOR

#include <algorithm>
#include <cstring>

namespace LibIO::Monitor::Backends {

    MonitorControls &Wayland::getInstance() {
        static Wayland instance;
        return instance;
    }

    Wayland::Wayland() {
        display = wl_display_connect(nullptr);
        if (!display)
            return;

        registry = wl_display_get_registry(display);

        static const wl_registry_listener registryListener = {
            .global = registryHandler,
            .global_remove = registryRemover
        };

        wl_registry_add_listener(registry, &registryListener, this);

        // De eerste roundtrip bindt de wl_output globals, de tweede
        // levert hun geometry/mode/scale/name/description-events.
        wl_display_roundtrip(display);
        wl_display_roundtrip(display);
    }

    Wayland::~Wayland() {
        for (Output &out : outputs) {
            if (out.output)
                wl_output_destroy(out.output);
        }
        outputs.clear();

        if (registry)
            wl_registry_destroy(registry);
        if (display)
            wl_display_disconnect(display);
    }

    Wayland::Output *Wayland::FindByGlobal(uint32_t name) {
        for (Output &out : outputs) {
            if (out.globalName == name)
                return &out;
        }
        return nullptr;
    }

    Wayland::Output *Wayland::FindByOutput(wl_output *output) {
        for (Output &out : outputs) {
            if (out.output == output)
                return &out;
        }
        return nullptr;
    }

    void Wayland::registryHandler(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
        auto *self = static_cast<Wayland *>(data);

        if (std::strcmp(interface, wl_output_interface.name) == 0) {
            // version 4 toevoegt de name/description-events; bind op
            // de hoogste versie die beide parties supported.
            const uint32_t bindVersion = std::min(version, 4u);

            auto *output = static_cast<wl_output *>(
                wl_registry_bind(registry, name, &wl_output_interface, bindVersion)
            );

            if (!output)
                return;

            static const wl_output_listener outputListener = {
                .geometry = geometryHandler,
                .mode = modeHandler,
                .done = doneHandler,
                .scale = scaleHandler,
                .name = nameHandler,
                .description = descriptionHandler
            };

            wl_output_add_listener(output, &outputListener, self);

            self->outputs.push_back(Output{name, output, {}, {}});
        }
    }

    void Wayland::registryRemover(void *data, wl_registry *, uint32_t name) {
        auto *self = static_cast<Wayland *>(data);

        // De compositor heeft de global vernietigd; het wl_output-object
        // is al dood, dus alleen uit de lijst halen.
        for (auto it = self->outputs.begin(); it != self->outputs.end(); ++it) {
            if (it->globalName == name) {
                self->outputs.erase(it);
                return;
            }
        }
    }

    void Wayland::geometryHandler(void *data, wl_output *output, int32_t x, int32_t y, int32_t, int32_t, int32_t, const char *, const char *, int32_t transform) {
        auto *self = static_cast<Wayland *>(data);

        Output *out = self->FindByOutput(output);
        if (!out)
            return;

        // make/model laat ik buiten beschouwing: de protocol-documentatie
        // adviseert name/description voor identificatie.
        out->info.x = x;
        out->info.y = y;
        out->info.transform = transform;
    }

    void Wayland::modeHandler(void *data, wl_output *output, uint32_t flags, int32_t width, int32_t height, int32_t refresh) {
        auto *self = static_cast<Wayland *>(data);

        Output *out = self->FindByOutput(output);
        if (!out)
            return;

        out->modes.push_back({
            width,
            height,
            refresh,
            (flags & WL_OUTPUT_MODE_CURRENT) != 0
        });
    }

    void Wayland::doneHandler(void *, wl_output *) {
        // Het done-event markeert het einde van een properties-burst.
        // Alle waarden zijn al door de andere handlers verzameld,
        // dus hier niets te doen.
    }

    void Wayland::scaleHandler(void *data, wl_output *output, int32_t factor) {
        auto *self = static_cast<Wayland *>(data);

        Output *out = self->FindByOutput(output);
        if (out && factor > 0)
            out->info.scale = factor;
    }

    void Wayland::nameHandler(void *data, wl_output *output, const char *name) {
        auto *self = static_cast<Wayland *>(data);

        Output *out = self->FindByOutput(output);
        if (out && name)
            out->info.name = name;
    }

    void Wayland::descriptionHandler(void *data, wl_output *output, const char *description) {
        auto *self = static_cast<Wayland *>(data);

        Output *out = self->FindByOutput(output);
        if (out && description)
            out->info.description = description;
    }

    std::vector<MonitorInfo> Wayland::GetMonitors() {
        if (!display)
            return {};

        // Events ophalen die sinds de laatste call zijn binnengekomen
        // (mode/geometry-wijzigingen, hotplug-removals).
        wl_display_roundtrip(display);

        std::vector<MonitorInfo> result;
        result.reserve(outputs.size());

        for (const Output &out : outputs) {
            MonitorInfo info = out.info;

            // De current mode is de laatste mode met de current-flag.
            // Servers die die flag niet sturen vallen terug op de
            // eerste aangeleverde mode.
            if (!out.modes.empty()) {
                const Mode *current = nullptr;
                for (const Mode &mode : out.modes) {
                    if (mode.current)
                        current = &mode;
                }

                if (!current)
                    current = &out.modes.front();

                info.width = current->width;
                info.height = current->height;
                info.refreshHz = current->refresh / 1000; // mHz -> Hz
            }

            result.push_back(std::move(info));
        }

        return result;
    }
}

#endif //WAYLAND_MONITOR