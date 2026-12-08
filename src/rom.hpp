#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

enum class RomError { None, NotFound, Unreadable, NoRomInZip, Unsupported, TooBig };

struct Rom {
    std::vector<uint8_t> data;
    std::string innerName;  // entry name when loaded from an archive, empty otherwise
};

// .md/.gen/.smd/.bin/.sms/.gg are read whole; for .zip and .7z the first entry with one
// of those extensions, in archive order. Limits, checked before reading: 8 MiB for the
// ROM (the largest Mega Drive ROM is 5 MiB, homebrew up to 8) and 16 MiB for an archive;
// bigger gives TooBig. Interleaved .smd dumps are left for the core to handle.
std::variant<Rom, RomError> loadRom(const std::string& path);
