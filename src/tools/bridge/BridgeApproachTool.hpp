#pragma once
#include <cstdint>
#include <vector>

#include "SC4Point.h"
#include "SC4Rect.h"
#include "../TerrainTool.hpp"
#include "BridgeApproachGeometry.hpp"

// The terrain change of a bridge placement. The preview draws it and the tool applies it.
struct BridgeApproachPlan {
    struct VertexDelta {
        int vertexX{};
        int vertexZ{};
        float currentHeight{};
        float targetHeight{};
        float influence{};

        [[nodiscard]] float PredictedHeight() const noexcept {
            return currentHeight + (targetHeight - currentHeight) * influence;
        }
        [[nodiscard]] float Delta() const noexcept { return PredictedHeight() - currentHeight; }
    };

    BridgeApproachGeometry::ApproachParams geometry{};
    float steepestGradePercent{0.0f};
    int tilesX{};
    int tilesZ{};
    std::vector<VertexDelta> vertices{};
    std::vector<int32_t> vertexIndex{}; // (tilesX + 1) x (tilesZ + 1), -1 = unchanged
    std::vector<SC4Point<int32_t>> tiles{};
    std::vector<SC4Rect<int32_t>> refreshRects{};

    [[nodiscard]] const VertexDelta* FindVertex(int vertexX, int vertexZ) const noexcept;
};

class BridgeApproachTool : public TerrainOperator {
public:
    explicit BridgeApproachTool(cISTETerrain* terrain);
    ~BridgeApproachTool() override = default;

    // A negative approachLength picks the length from maxGrade.
    [[nodiscard]] BridgeApproachPlan BuildPlan(
        const BridgePlacement& placement,
        float bridgeHeight,
        float approachLength,
        float maxGrade,
        float widthTiles,
        bool useTapering,
        BridgeApproachGeometry::ApproachSideMode sideMode
    ) const;

    bool CreateBridgeApproaches(
        int startTileX, int startTileZ,
        int endTileX, int endTileZ,
        float bridgeHeight,
        float approachLength,
        float maxGrade,
        float widthTiles,
        bool useTapering = false,
        BridgeApproachGeometry::ApproachSideMode sideMode = BridgeApproachGeometry::ApproachSideMode::Both
    );

private:
    static float SampleTileHeight_(void* context, int tileX, int tileZ);

    void PlanSingleApproach_(
        BridgeApproachPlan& plan,
        int startTileX, int startTileZ,
        int endTileX, int endTileZ,
        float startHeight,
        float endHeight,
        float widthTiles,
        const char* label,
        bool useTapering
    ) const;

    void PlanTileWidth_(
        BridgeApproachPlan& plan,
        int centerTileX, int centerTileZ,
        float baseHeight,
        float widthTiles,
        bool slopeInX,
        float heightStep,
        bool reverseGradient,
        bool useTapering
    ) const;

    void PlanTile_(
        BridgeApproachPlan& plan,
        int tileX, int tileZ,
        float baseHeight,
        float influence,
        bool slopeInX,
        float heightStep,
        bool reverseGradient
    ) const;
};
