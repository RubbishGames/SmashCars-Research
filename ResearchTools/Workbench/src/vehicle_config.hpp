#pragma once

#include <string>
#include <string_view>
#include <optional>
#include <vector>

namespace research {

struct VehicleCatalogEntry {
    std::string id;
    std::string mesh;
    std::string mesh_only;
    std::string multiplayer_id;
    std::string virus_run_id;
};

std::optional<std::vector<std::string>> read_common_dependencies(std::string_view lua);
std::vector<VehicleCatalogEntry> read_lua_vehicle_catalog(std::string_view lua);

}
