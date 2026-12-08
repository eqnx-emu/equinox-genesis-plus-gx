#include "core.hpp"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>

#include "core_options.hpp"
#include "libretro.h"

namespace {

Core* g_core = nullptr;
std::string g_systemDir;
bool g_rgb565 = false;
bool g_optionsChanged = false;  // GET_VARIABLE_UPDATE reports it once

// GET_GAME_INFO_EXT: Genesis Plus GX asks for a full path, but takes the ROM from memory
// when the frontend answers this. The strings live until the next load.
struct GameInfoExt {
    std::string fullPath, dir, name, ext;
    retro_game_info_ext info{};
};
GameInfoExt g_ext;

// Fills g_ext for the ROM. file is the name the core sees: the archive entry for a .zip
// or .7z, the ROM path otherwise.
void fillGameInfoExt(const Rom& rom, const std::string& romPath) {
    const std::string& file = rom.innerName.empty() ? romPath : rom.innerName;
    const auto slash = romPath.find_last_of("/\\");
    g_ext.dir = slash == std::string::npos ? std::string{} : romPath.substr(0, slash);
    const auto fileSlash = file.find_last_of("/\\");
    std::string base = fileSlash == std::string::npos ? file : file.substr(fileSlash + 1);
    const auto dot = base.find_last_of('.');
    g_ext.name = dot == std::string::npos ? base : base.substr(0, dot);
    g_ext.ext = dot == std::string::npos ? std::string{} : base.substr(dot + 1);
    std::transform(g_ext.ext.begin(), g_ext.ext.end(), g_ext.ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    g_ext.fullPath = romPath;

    g_ext.info = {};
    g_ext.info.full_path = rom.innerName.empty() ? g_ext.fullPath.c_str() : nullptr;
    g_ext.info.archive_path = rom.innerName.empty() ? nullptr : g_ext.fullPath.c_str();
    g_ext.info.archive_file = rom.innerName.empty() ? nullptr : rom.innerName.c_str();
    g_ext.info.dir = g_ext.dir.c_str();
    g_ext.info.name = g_ext.name.c_str();
    g_ext.info.ext = g_ext.ext.c_str();
    g_ext.info.meta = nullptr;
    g_ext.info.data = rom.data.data();
    g_ext.info.size = rom.data.size();
    g_ext.info.file_in_archive = !rom.innerName.empty();
    g_ext.info.persistent_data = false;
}

void logCb(enum retro_log_level level, const char* fmt, ...) {
    if (level < RETRO_LOG_WARN) return;
    std::va_list ap;
    va_start(ap, fmt);
    std::fprintf(stderr, "[genesis-plus-gx] ");
    std::vfprintf(stderr, fmt, ap);
    va_end(ap);
}

bool envCb(unsigned cmd, void* data) {
    switch (cmd) {
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
            const auto fmt = *static_cast<const enum retro_pixel_format*>(data);
            g_rgb565 = fmt == RETRO_PIXEL_FORMAT_RGB565;
            return g_rgb565;
        }
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
            *static_cast<const char**>(data) = g_systemDir.c_str();
            return true;
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
            static_cast<retro_log_callback*>(data)->log = logCb;
            return true;
        case RETRO_ENVIRONMENT_GET_CAN_DUPE:
            *static_cast<bool*>(data) = true;
            return true;
        case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
            return true;
        case RETRO_ENVIRONMENT_GET_VARIABLE: {
            auto* var = static_cast<retro_variable*>(data);
            var->value = coreOptionValue(var->key);
            return var->value != nullptr;
        }
        case RETRO_ENVIRONMENT_GET_GAME_INFO_EXT:
            *static_cast<const retro_game_info_ext**>(data) = &g_ext.info;
            return true;
        case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
            *static_cast<bool*>(data) = g_optionsChanged;
            g_optionsChanged = false;
            return true;
        default:
            return false;  // other core options and the rest: defaults
    }
}

void videoCb(const void* data, unsigned w, unsigned h, size_t pitch) {
    if (g_core && g_core->onVideo && data) g_core->onVideo(data, w, h, pitch);
}

void audioSampleCb(int16_t l, int16_t r) {
    if (g_core && g_core->onAudio) {
        const int16_t s[2] = {l, r};
        g_core->onAudio(s, 1);
    }
}

size_t audioBatchCb(const int16_t* data, size_t frames) {
    if (g_core && g_core->onAudio) g_core->onAudio(data, frames);
    return frames;
}

void inputPollCb() {}

int16_t inputStateCb(unsigned port, unsigned device, unsigned /*index*/, unsigned id) {
    if (device != RETRO_DEVICE_JOYPAD || !g_core || !g_core->onInput) return 0;
    return g_core->onInput(port, id);
}

}  // namespace

Core::~Core() { unload(); }

bool Core::load(const Rom& rom, const std::string& systemDir, const std::string& romPath) {
    if (loaded_ || g_core) return false;
    g_core = this;
    g_systemDir = systemDir;

    retro_set_environment(envCb);
    retro_init();
    retro_set_video_refresh(videoCb);
    retro_set_audio_sample(audioSampleCb);
    retro_set_audio_sample_batch(audioBatchCb);
    retro_set_input_poll(inputPollCb);
    retro_set_input_state(inputStateCb);

    retro_system_info info{};
    retro_get_system_info(&info);
    if (info.need_fullpath) {
        std::fprintf(stderr, "core needs a full path, unsupported\n");
        retro_deinit();
        g_core = nullptr;
        return false;
    }

    retro_game_info game{};
    const std::string& name = rom.innerName.empty() ? romPath : rom.innerName;
    game.path = name.c_str();
    game.data = rom.data.data();
    game.size = rom.data.size();
    if (!retro_load_game(&game)) {
        retro_deinit();
        g_core = nullptr;
        return false;
    }
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);

    retro_system_av_info av{};
    retro_get_system_av_info(&av);
    if (av.timing.fps > 0) fps_ = av.timing.fps;
    if (av.timing.sample_rate > 0) sampleRate_ = av.timing.sample_rate;
    // Before the first frame the core reports the whole SRAM (64 KiB) when the cart has
    // one; once running it only counts up to the last changed byte. Keep the first size,
    // so the .srm and the resume check never change size from one frame to the next.
    saveRamSize_ = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    loaded_ = true;
    return true;
}

void Core::reset() {
    if (loaded_) retro_reset();
}

void Core::runFrame() {
    if (loaded_) retro_run();
}

void Core::unload() {
    if (!loaded_) return;
    retro_unload_game();
    retro_deinit();
    loaded_ = false;
    g_core = nullptr;
}

std::span<uint8_t> Core::saveRam() {
    if (!loaded_) return {};
    const size_t n = saveRamSize_;
    void* p = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (!n || !p) return {};
    return {static_cast<uint8_t*>(p), n};
}

std::vector<uint8_t> Core::serialize() {
    if (!loaded_) return {};
    std::vector<uint8_t> out(retro_serialize_size());
    if (out.empty() || !retro_serialize(out.data(), out.size())) return {};
    return out;
}

bool Core::unserialize(std::span<const uint8_t> state) {
    return loaded_ && !state.empty() && retro_unserialize(state.data(), state.size());
}
