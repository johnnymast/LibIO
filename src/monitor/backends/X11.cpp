#include "X11.hpp"

#ifdef X11_MONITOR

#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>

namespace LibIO::Monitor::Backends {

    MonitorControls &X11::getInstance() {
        static X11 instance;
        return instance;
    }

    X11::X11() {
        display = XOpenDisplay(nullptr);
    }

    X11::~X11() {
        if (display)
            XCloseDisplay(display);
    }

    std::vector<MonitorInfo> X11::GetMonitors() {
        if (!display)
            return {};

        // De XRANDR-extensie moet eerst gequeryd worden voordat de
        // resterende XRR-calls geldig zijn.
        int op, err;
        if (!XRRQueryExtension(display, &op, &err))
            return {};

        Window root = DefaultRootWindow(display);

        // Current-resources: uses de cached server-state, geen blocking
        // roundtrip nodig (in tegenstelling tot XRRGetScreenResources).
        XRRScreenResources *res = XRRGetScreenResourcesCurrent(display, root);
        if (!res)
            return {};

        std::vector<MonitorInfo> result;
        result.reserve(res->noutput);

        for (int i = 0; i < res->noutput; ++i) {
            XRROutputInfo *out = XRRGetOutputInfo(display, res, res->outputs[i]);
            if (!out)
                continue;

            // Alleen outputs met een actieve CRTC tellen mee als monitor
            // (gelijk aan wl_output globals: alleen actieve outputs).
            // Connection-state filter ik niet: XWayland meldt alles als
            // ConnectionUnknown (0) en dat is geen bruikbare informatie.
            if (out->crtc == None) {
                XRRFreeOutputInfo(out);
                continue;
            }

            XRRCrtcInfo *crtc = XRRGetCrtcInfo(display, res, out->crtc);
            if (!crtc) {
                XRRFreeOutputInfo(out);
                continue;
            }

            MonitorInfo info;
            info.name = out->name ? out->name : "";
            // X11 heeft geen monitor-description-string (in tegenstelling
            // tot wl_output.description). Laat leeg.
            info.description.clear();
            info.x = crtc->x;
            info.y = crtc->y;

            // De current mode van de CRTC: dimensions + refresh rate.
            // We gebruiken de mode-dimensions (native panel res) in
            // plaats van de CRTC-footprint, zodat de semantics matchen
            // met de Wayland-backend (die ook mode-dims rapporteert).
            const XRRModeInfo *mode = nullptr;
            if (crtc->mode != None) {
                for (int m = 0; m < res->nmode; ++m) {
                    if (res->modes[m].id == crtc->mode) {
                        mode = &res->modes[m];
                        break;
                    }
                }
            }

            if (mode) {
                info.width = static_cast<int32_t>(mode->width);
                info.height = static_cast<int32_t>(mode->height);

                // Refresh = dotClock / (hTotal * vTotal).
                if (mode->dotClock > 0 && mode->hTotal > 0 && mode->vTotal > 0) {
                    const double hz = static_cast<double>(mode->dotClock) /
                                      (static_cast<double>(mode->hTotal) *
                                       static_cast<double>(mode->vTotal));
                    info.refreshHz = static_cast<int32_t>(hz); // afkappen, zoals Wayland
                }
            } else {
                // Fallback op de CRTC-afmetingen als er geen mode gevonden is.
                info.width = static_cast<int32_t>(crtc->width);
                info.height = static_cast<int32_t>(crtc->height);
            }

            // CRTC-rotation -> wl_output_transform equivalent.
            // XRandR gebruikt bitmasks: RR_Rotate_0=1, _90=2, _180=4, _270=8.
            // wl_output_transform: 0=normal, 1=90, 2=180, 3=270.
            //
            // NB: XWayland bakt rotatie in de geometrie en rapporteert
            // RR_Rotate_0, dus transform kan 0 zijn zelfs voor een
            // geroteerde output (op echte Xorg servers wel niet).
            switch (crtc->rotation) {
                case RR_Rotate_90:  info.transform = 1; break;
                case RR_Rotate_180: info.transform = 2; break;
                case RR_Rotate_270: info.transform = 3; break;
                default:            info.transform = 0; break;
            }

            // X11 heeft geen per-output scaling factor (wl_output.scale).
            info.scale = 1;

            result.push_back(std::move(info));

            XRRFreeCrtcInfo(crtc);
            XRRFreeOutputInfo(out);
        }

        XRRFreeScreenResources(res);
        return result;
    }
}

#endif //X11_MONITOR