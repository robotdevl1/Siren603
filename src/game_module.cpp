#include "game_module.h"

// tools/romsets.json (MAME 0.289's table, made by core/tools/dev/mame_romsets.py), built in by CMake
extern "C" { extern const unsigned char romsets_json[]; extern const size_t romsets_json_size; }

namespace siren {
std::string Module::romsets() const { return std::string((const char*)romsets_json, romsets_json_size); }
}
