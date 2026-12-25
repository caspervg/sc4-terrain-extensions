#pragma once

#include <cstdint>

struct BridgeDragState {
    int32_t startX{0};
    int32_t startZ{0};
    int32_t currentX{0};
    int32_t currentZ{0};
    int32_t hoverX{-1}; // -1 = not on the map
    int32_t hoverZ{-1};
};
