#include "doctest/doctest.h"

#include <cstring>

#include "system.hpp"

TEST_CASE("system from the extension") {
    CHECK(systemFor("sdmc:/equinox/roms/md/Sonic the Hedgehog (USA, Europe).md") == System::MegaDrive);
    CHECK(systemFor("Streets of Rage 2 (USA).gen") == System::MegaDrive);
    CHECK(systemFor("Gunstar Heroes.smd") == System::MegaDrive);
    CHECK(systemFor("Phantasy Star IV.bin") == System::MegaDrive);
    CHECK(systemFor("sdmc:/equinox/roms/sms/Alex Kidd in Miracle World (USA, Europe).sms") == System::MasterSystem);
    CHECK(systemFor("sdmc:/equinox/roms/gg/Sonic Chaos (USA, Europe).gg") == System::GameGear);
}

TEST_CASE("system ignores case and folders with dots") {
    CHECK(systemFor("WONDER BOY.SMS") == System::MasterSystem);
    CHECK(systemFor("Shinobi.Gg") == System::GameGear);
    CHECK(systemFor("/roms/v1.sms/Game.md") == System::MegaDrive);
    CHECK(systemFor("C:\roms\gg.d\Columns.gg") == System::GameGear);
}

TEST_CASE("system without an extension is Mega Drive") {
    CHECK(systemFor("") == System::MegaDrive);
    CHECK(systemFor("game") == System::MegaDrive);
    CHECK(systemFor("/roms/a.sms/game") == System::MegaDrive);
}

TEST_CASE("console and room names") {
    CHECK(std::strcmp(consoleName(System::MegaDrive), "Mega Drive") == 0);
    CHECK(std::strcmp(consoleName(System::MasterSystem), "Master System") == 0);
    CHECK(std::strcmp(consoleName(System::GameGear), "Game Gear") == 0);
    CHECK(std::strcmp(roomName(System::MegaDrive), "MD") == 0);
    CHECK(std::strcmp(roomName(System::MasterSystem), "SMS") == 0);
    CHECK(std::strcmp(roomName(System::GameGear), "GG") == 0);
}
