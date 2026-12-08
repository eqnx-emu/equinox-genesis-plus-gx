#include "system.hpp"

#include <algorithm>
#include <cctype>

System systemFor(const std::string& fileName) {
    const auto slash = fileName.find_last_of("/\\");
    const std::string base = slash == std::string::npos ? fileName : fileName.substr(slash + 1);
    const auto dot = base.find_last_of('.');
    if (dot == std::string::npos) return System::MegaDrive;
    std::string ext = base.substr(dot);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
    if (ext == ".sms") return System::MasterSystem;
    if (ext == ".gg") return System::GameGear;
    return System::MegaDrive;
}

const char* consoleName(System system) {
    switch (system) {
        case System::MasterSystem: return "Master System";
        case System::GameGear: return "Game Gear";
        case System::MegaDrive: break;
    }
    return "Mega Drive";
}

const char* roomName(System system) {
    switch (system) {
        case System::MasterSystem: return "SMS";
        case System::GameGear: return "GG";
        case System::MegaDrive: break;
    }
    return "MD";
}
