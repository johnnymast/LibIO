#include <LibIO/LibIO.hpp>
#include <iostream>

int main() {
    MonitorControls *monitors = LibIO::GetMonitorControls();
    if (!monitors) {
        std::cerr << "No monitor backend compiled in\n";
        return 1;
    }

    const auto list = monitors->GetMonitors();
    std::cout << "Monitors found: " << list.size() << "\n";

    for (size_t i = 0; i < list.size(); ++i) {
        const auto &m = list[i];
        std::cout << "[" << i << "] name='" << m.name << "' desc='" << m.description << "'\n"
                  << "     pos=(" << m.x << ", " << m.y << ")  size=" << m.width << "x" << m.height
                  << "  refresh=" << m.refreshHz << "Hz  scale=" << m.scale
                  << "  transform=" << m.transform << "\n";
    }
    return 0;
}