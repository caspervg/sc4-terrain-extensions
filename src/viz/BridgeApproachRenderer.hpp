#pragma once

#include "cISTETerrain.h"
#include "tools/bridge/BridgeApproachTool.hpp"
#include "OverlayRenderer.hpp"

class BridgeApproachRenderer : public OverlayRenderer {
public:
    static constexpr auto kLayerGround = 0u;
    static constexpr auto kLayerFill = 1u;
    static constexpr auto kLayerOutline = 2u;
    static constexpr auto kLayerMarkers = 3u;
    static constexpr auto kLayerHover = 4u;

    BridgeApproachRenderer() = default;

    void Update(
        cISTETerrain* terrain,
        const BridgeApproachPlan& plan,
        bool showHeightMarkers,
        bool isValid
    );

    void ShowHoverTile(cISTETerrain* terrain, int tileX, int tileZ);
    void ClearHoverTile();
    void ClearAll();

private:
    void BuildGround_(cISTETerrain* terrain, const BridgeApproachPlan& plan);
    void BuildDeck_(cISTETerrain* terrain, const BridgeApproachPlan& plan, bool isValid);
    void BuildFill_(cISTETerrain* terrain, const BridgeApproachPlan& plan, bool isValid);
    void BuildMarkers_(const BridgeApproachPlan& plan);
};
