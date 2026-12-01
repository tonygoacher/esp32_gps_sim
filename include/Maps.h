#pragma once

#include "MapConfig.h"

// Include generated map headers here. To add a map, run create_map_header.py
// and add its generated header to this list.
#include "maps/Oldham.h"

// Select the map used by the simulator at compile time.
#define SELECTED_MAP OldhamMap

// This header is included by multiple translation units. The reference needs
// internal linkage to avoid multiple-definition linker errors.
static constexpr const MapConfig& ActiveMap = SELECTED_MAP;
