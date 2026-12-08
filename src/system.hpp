#pragma once

#include <string>

// The three consoles this runner plays. Equinox opens it from the Mega Drive, Master
// System and Game Gear rooms; the core picks the hardware from the same extension.
enum class System { MegaDrive, MasterSystem, GameGear };

// From the ROM's file name (for an archive, the entry name): .sms is Master System, .gg
// Game Gear, anything else (.md, .gen, .smd, .bin) Mega Drive. Case does not matter.
System systemFor(const std::string& fileName);

const char* consoleName(System system);  // "Mega Drive", "Master System", "Game Gear"
const char* roomName(System system);     // the pause menu tag: "MD", "SMS", "GG"
