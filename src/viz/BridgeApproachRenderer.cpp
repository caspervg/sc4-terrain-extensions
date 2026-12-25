#include "BridgeApproachRenderer.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kTileSize = 16.0f;
constexpr float kGroundHeightOffset = 0.05f;
constexpr float kHoverHeightOffset = 0.09f;
constexpr float kOverlayHeightOffset = 0.20f;
constexpr float kHoverThickness = 2.5f;
constexpr float kMarkerThickness = 2.0f;
constexpr float kOutlineThickness = 3.0f;
constexpr float kRailThickness = 1.5f;
constexpr float kDeckThickness = 2.0f;
constexpr float kNodeCrossSize = 1.55f;
constexpr float kSideStrutThickness = 1.5f;
constexpr uint32_t kGroundColor = 0x4A9A9A9Au;
constexpr uint32_t kHoverColor = 0xD0101010u;
constexpr uint32_t kInvalidColor = 0xD0C84A4Au;

uint32_t ColorForDelta(const float delta) {
    if (delta > 0.25f) {
        return 0xD030C050;
    }
    if (delta < -0.25f) {
        return 0xD0C84A4A;
    }
    return 0xD0D0D0D0;
}

uint32_t NodeColorForDelta(const float delta) {
    const float magnitude = std::min(std::abs(delta), 20.0f) / 20.0f;
    const uint8_t alpha = static_cast<uint8_t>(128 + magnitude * 110.0f);

    if (delta > 0.05f) {
        const uint8_t green = static_cast<uint8_t>(165 + magnitude * 70.0f);
        return (static_cast<uint32_t>(alpha) << 24)
            | (0x20u << 16)
            | (static_cast<uint32_t>(green) << 8)
            | 0x48u;
    }

    if (delta < -0.05f) {
        const uint8_t red = static_cast<uint8_t>(185 + magnitude * 55.0f);
        return (static_cast<uint32_t>(alpha) << 24)
            | (static_cast<uint32_t>(red) << 16)
            | (0x48u << 8)
            | 0x48u;
    }

    return 0x70C8C8C8u;
}
}

void BridgeApproachRenderer::Update(
    cISTETerrain* terrain,
    const BridgeApproachPlan& plan,
    const bool showHeightMarkers,
    const bool isValid) {
    if (!terrain) {
        ClearAll();
        return;
    }

    ClearAll();
    BuildGround_(terrain, plan);
    BuildDeck_(terrain, plan, isValid);
    BuildFill_(terrain, plan, isValid);
    if (showHeightMarkers) {
        BuildMarkers_(plan);
    }
}

void BridgeApproachRenderer::ShowHoverTile(cISTETerrain* terrain, const int tileX, const int tileZ) {
    ClearLayer(kLayerHover);
    if (!terrain) {
        return;
    }

    const OverlayVertex a{tileX * 16.0f, terrain->GetAltitudeAtVertex(tileX, tileZ) + kHoverHeightOffset, tileZ * 16.0f, kHoverColor};
    const OverlayVertex b{(tileX + 1) * 16.0f, terrain->GetAltitudeAtVertex(tileX + 1, tileZ) + kHoverHeightOffset, tileZ * 16.0f, kHoverColor};
    const OverlayVertex c{(tileX + 1) * 16.0f, terrain->GetAltitudeAtVertex(tileX + 1, tileZ + 1) + kHoverHeightOffset, (tileZ + 1) * 16.0f, kHoverColor};
    const OverlayVertex d{tileX * 16.0f, terrain->GetAltitudeAtVertex(tileX, tileZ + 1) + kHoverHeightOffset, (tileZ + 1) * 16.0f, kHoverColor};

    EmitScreenLine(a, b, kHoverThickness, kHoverColor, kLayerHover);
    EmitScreenLine(b, c, kHoverThickness, kHoverColor, kLayerHover);
    EmitScreenLine(c, d, kHoverThickness, kHoverColor, kLayerHover);
    EmitScreenLine(d, a, kHoverThickness, kHoverColor, kLayerHover);
}

void BridgeApproachRenderer::ClearHoverTile() {
    ClearLayer(kLayerHover);
}

void BridgeApproachRenderer::ClearAll() {
    ClearLayer(kLayerGround);
    ClearLayer(kLayerFill);
    ClearLayer(kLayerOutline);
    ClearLayer(kLayerMarkers);
    ClearLayer(kLayerHover);
}

void BridgeApproachRenderer::BuildGround_(cISTETerrain* terrain, const BridgeApproachPlan& plan) {
    const auto corner = [&](const int vertexX, const int vertexZ) {
        return OverlayVertex{
            vertexX * kTileSize,
            terrain->GetAltitudeAtVertex(vertexX, vertexZ) + kGroundHeightOffset,
            vertexZ * kTileSize,
            kGroundColor};
    };

    for (const auto& tile : plan.tiles) {
        EmitQuad(corner(tile.x, tile.y), corner(tile.x + 1, tile.y),
                 corner(tile.x + 1, tile.y + 1), corner(tile.x, tile.y + 1),
                 kGroundColor, kLayerGround);
    }
}

void BridgeApproachRenderer::BuildDeck_(
    cISTETerrain* terrain,
    const BridgeApproachPlan& plan,
    const bool isValid) {
    const auto& p = plan.geometry;
    const float halfWidth = static_cast<float>(p.effectiveWidthTiles) * kTileSize * 0.5f;
    const float terrainHeight = (terrain->GetAltitudeAtNearestGrid(p.bridgeStartWorldX, p.bridgeStartWorldZ)
        + terrain->GetAltitudeAtNearestGrid(p.bridgeEndWorldX, p.bridgeEndWorldZ)) * 0.5f;
    const uint32_t color = isValid ? ColorForDelta(p.bridgeHeight - terrainHeight) : kInvalidColor;

    const auto corner = [&](const float worldX, const float worldZ, const float side) {
        return OverlayVertex{
            worldX + p.perpX * halfWidth * side,
            p.bridgeHeight + kOverlayHeightOffset,
            worldZ + p.perpZ * halfWidth * side,
            color};
    };
    const OverlayVertex v1 = corner(p.bridgeStartWorldX, p.bridgeStartWorldZ, -1.0f);
    const OverlayVertex v2 = corner(p.bridgeStartWorldX, p.bridgeStartWorldZ, 1.0f);
    const OverlayVertex v3 = corner(p.bridgeEndWorldX, p.bridgeEndWorldZ, 1.0f);
    const OverlayVertex v4 = corner(p.bridgeEndWorldX, p.bridgeEndWorldZ, -1.0f);

    EmitScreenLine(v1, v2, kOutlineThickness, color, kLayerOutline);
    EmitScreenLine(v2, v3, kDeckThickness, color, kLayerOutline);
    EmitScreenLine(v3, v4, kOutlineThickness, color, kLayerOutline);
    EmitScreenLine(v4, v1, kDeckThickness, color, kLayerOutline);
}

void BridgeApproachRenderer::BuildFill_(
    cISTETerrain* terrain,
    const BridgeApproachPlan& plan,
    const bool isValid) {
    const auto point = [](const BridgeApproachPlan::VertexDelta& vertex, const uint32_t color) {
        return OverlayVertex{
            vertex.vertexX * kTileSize,
            vertex.PredictedHeight() + kOverlayHeightOffset,
            vertex.vertexZ * kTileSize,
            color};
    };

    constexpr int kNeighbours[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    for (const auto& vertex : plan.vertices) {
        for (int i = 0; i < 4; ++i) {
            const int neighbourX = vertex.vertexX + kNeighbours[i][0];
            const int neighbourZ = vertex.vertexZ + kNeighbours[i][1];
            const auto* neighbour = plan.FindVertex(neighbourX, neighbourZ);

            if (neighbour) {
                if (i >= 2) continue; // The other vertex draws this line.
                const uint32_t color = isValid
                    ? NodeColorForDelta((vertex.Delta() + neighbour->Delta()) * 0.5f)
                    : kInvalidColor;
                EmitScreenLine(point(vertex, color), point(*neighbour, color),
                               kRailThickness, color, kLayerFill);
            } else if (neighbourX >= 0 && neighbourZ >= 0
                && neighbourX <= plan.tilesX && neighbourZ <= plan.tilesZ) {
                // The tile outside the approach slopes to its unchanged vertices.
                const uint32_t color = isValid ? NodeColorForDelta(vertex.Delta()) : kInvalidColor;
                EmitScreenLine(point(vertex, color),
                               {neighbourX * kTileSize,
                                terrain->GetAltitudeAtVertex(neighbourX, neighbourZ) + kOverlayHeightOffset,
                                neighbourZ * kTileSize,
                                color},
                               kSideStrutThickness, color, kLayerFill);
            }
        }
    }
}

void BridgeApproachRenderer::BuildMarkers_(const BridgeApproachPlan& plan) {
    for (const auto& vertex : plan.vertices) {
        const uint32_t color = NodeColorForDelta(vertex.Delta());
        const float worldX = vertex.vertexX * kTileSize;
        const float worldZ = vertex.vertexZ * kTileSize;
        const float predictedHeight = vertex.PredictedHeight() + kOverlayHeightOffset;

        if (std::abs(vertex.Delta()) > 0.05f) {
            EmitScreenLine({worldX, vertex.currentHeight + 0.03f, worldZ, color},
                     {worldX, predictedHeight, worldZ, color},
                     kMarkerThickness, color, kLayerMarkers);
        }
        EmitScreenLine({worldX - kNodeCrossSize, predictedHeight, worldZ, color},
                 {worldX + kNodeCrossSize, predictedHeight, worldZ, color},
                 kMarkerThickness, color, kLayerMarkers);
        EmitScreenLine({worldX, predictedHeight, worldZ - kNodeCrossSize, color},
                 {worldX, predictedHeight, worldZ + kNodeCrossSize, color},
                 kMarkerThickness, color, kLayerMarkers);
    }
}
