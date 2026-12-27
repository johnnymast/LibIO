#pragma once

#include "export.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace LibIO::Monitor {

    /**
     * Snapshot van een monitor zoals de compositor die adverteert.
     */
    struct MonitorInfo {
        /**
         * Naam van de output, bv. "HDMI-A-1" of "WL-1".
         * Leeg op compositors ouder dan wl_output version 4.
         */
        std::string name;

        /**
         * Menselijke beschrijving van de output, bv. "Dell UltraSharp".
         * Leeg als de compositor er geen aan levert.
         */
        std::string description;

        /**
         * Positie van de output in de global compositor space.
         */
        int32_t x = 0;
        int32_t y = 0;

        /**
         * Breedte en hoogte van de current mode, in hardware units.
         */
        int32_t width = 0;
        int32_t height = 0;

        /**
         * Refresh rate van de current mode in Hz. 0 wanneer de rate
         * onbekend of niet zinvol is (virtuele outputs). Breukdelen
         * worden afgekapt: 59.94 Hz -> 59.
         */
        int32_t refreshHz = 0;

        /**
         * Scaling factor van de output (wl_output.scale), standaard 1.
         */
        int32_t scale = 1;

        /**
         * Transformatie van de output (wl_output_transform), 0 = normal.
         */
        int32_t transform = 0;
    };

    class LIBIO_API MonitorControls {
    public:
        virtual ~MonitorControls() = default;

        /**
         * Alle monitors die de compositor adverteert, elk met de
         * current geometry en mode. De volgorde is niet gegarandeerd.
         * Lege list wanneer er geen display beschikbaar is.
         */
        virtual std::vector<MonitorInfo> GetMonitors() = 0;
    };
}