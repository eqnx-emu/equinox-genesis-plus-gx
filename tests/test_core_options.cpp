#include "core_options.hpp"

#include <cstring>

#include "doctest/doctest.h"

TEST_CASE("the core NTSC filter is always off: NTSC is a shader") {
    CHECK(std::strcmp(coreOptionValue("genesis_plus_gx_blargg_ntsc_filter"), "disabled") == 0);
}

TEST_CASE("other core options are left to the core defaults") {
    CHECK(coreOptionValue("genesis_plus_gx_overclock") == nullptr);
    CHECK(coreOptionValue("genesis_plus_gx_blargg_ntsc_filter_extra") == nullptr);
    CHECK(coreOptionValue("") == nullptr);
    CHECK(coreOptionValue(nullptr) == nullptr);
}
