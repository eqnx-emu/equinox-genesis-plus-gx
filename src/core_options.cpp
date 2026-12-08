#include "core_options.hpp"

#include <cstring>

const char* coreOptionValue(const char* key) {
    if (key && std::strcmp(key, "genesis_plus_gx_blargg_ntsc_filter") == 0) return "disabled";
    return nullptr;
}
