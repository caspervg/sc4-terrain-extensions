#include "BridgeApproachTool.hpp"
#include "BridgeApproachGeometry.hpp"
#include "BridgePlacement.hpp"
#include "utils/Logger.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kTileSizeMetres = 16.0f;
}

BridgeApproachTool::BridgeApproachTool(cISTETerrain* terrain) : TerrainOperator(terrain) {}

const BridgeApproachPlan::VertexDelta* BridgeApproachPlan::FindVertex(
	const int vertexX, const int vertexZ) const noexcept {
	if (vertexX < 0 || vertexZ < 0 || vertexX > tilesX || vertexZ > tilesZ || vertexIndex.empty()) {
		return nullptr;
	}

	const int32_t index = vertexIndex[static_cast<size_t>(vertexZ) * (tilesX + 1) + vertexX];
	return index < 0 ? nullptr : &vertices[static_cast<size_t>(index)];
}

float BridgeApproachTool::SampleTileHeight_(void* context, const int tileX, const int tileZ) {
	return BridgeApproachGeometry::SampleTileAverageHeight(static_cast<cISTETerrain*>(context), tileX, tileZ);
}

BridgeApproachPlan BridgeApproachTool::BuildPlan(
	const BridgePlacement& placement,
	const float bridgeHeight,
	const float approachLength,
	const float maxGrade,
	const float widthTiles,
	const bool useTapering,
	const BridgeApproachGeometry::ApproachSideMode sideMode) const {
	BridgeApproachPlan plan{};
	plan.tilesX = static_cast<int>(terrain_->CellCountX());
	plan.tilesZ = static_cast<int>(terrain_->CellCountZ());
	plan.vertexIndex.assign(static_cast<size_t>(plan.tilesX + 1) * (plan.tilesZ + 1), -1);
	plan.geometry = BridgeApproachGeometry::BuildApproachParams(
		placement,
		bridgeHeight,
		maxGrade,
		widthTiles,
		plan.tilesX - 1,
		plan.tilesZ - 1,
		&BridgeApproachTool::SampleTileHeight_,
		terrain_
	);
	const auto& geometry = plan.geometry;

	const auto planSide = [&](const int bridgeX, const int bridgeZ, const float dirX, const float dirZ,
	                          const float autoLength, const bool levelOnly, const char* label) {
		const int length = levelOnly
			? 1
			: static_cast<int>(std::ceil(approachLength < 0.0f ? autoLength : approachLength));
		const int endX = std::clamp(bridgeX + static_cast<int>(std::lround(dirX)) * length, 0, plan.tilesX - 1);
		const int endZ = std::clamp(bridgeZ + static_cast<int>(std::lround(dirZ)) * length, 0, plan.tilesZ - 1);
		const float endHeight = levelOnly
			? bridgeHeight
			: BridgeApproachGeometry::SampleTileAverageHeight(terrain_, endX, endZ);

		PlanSingleApproach_(plan, bridgeX, bridgeZ, endX, endZ, bridgeHeight, endHeight,
		                    widthTiles, label, useTapering);
	};

	const bool levelOnly = sideMode == BridgeApproachGeometry::ApproachSideMode::None;
	if (levelOnly || BridgeApproachGeometry::IncludesStartApproach(sideMode)) {
		planSide(placement.bridgeStartX, placement.bridgeStartZ, geometry.startDirX, geometry.startDirZ,
		         geometry.startApproachLength, levelOnly, "start");
	}
	if (levelOnly || BridgeApproachGeometry::IncludesEndApproach(sideMode)) {
		planSide(placement.bridgeEndX, placement.bridgeEndZ, geometry.endDirX, geometry.endDirZ,
		         geometry.endApproachLength, levelOnly, "end");
	}

	return plan;
}

bool BridgeApproachTool::CreateBridgeApproaches(
	int startTileX, int startTileZ,
	int endTileX, int endTileZ,
	float bridgeHeight,
	float approachLength,
	float maxGrade,
	float widthTiles,
	bool useTapering,
	const BridgeApproachGeometry::ApproachSideMode sideMode) {
	const auto placement = ComputeBridgePlacement(
		startTileX, startTileZ,
		endTileX, endTileZ
	);
	if (!placement.has_value()) {
		LOG_DEBUG("BridgeApproachTool: start and end are the same point");
		return false;
	}

	const auto plan = BuildPlan(
		*placement, bridgeHeight, approachLength, maxGrade, widthTiles, useTapering, sideMode);

	for (const auto& vertex : plan.vertices) {
		if (std::abs(vertex.Delta()) > 0.001f) {
			SetAltitudeAtVertex(vertex.vertexX, vertex.vertexZ, vertex.PredictedHeight());
		}
	}
	for (const auto& rect : plan.refreshRects) {
		Refresh(rect);
	}

	return true;
}

void BridgeApproachTool::PlanSingleApproach_(
	BridgeApproachPlan& plan,
	int startTileX, int startTileZ,
	int endTileX, int endTileZ,
	float startHeight,
	float endHeight,
	float widthTiles,
	const char* label,
	const bool useTapering) const {
	const int tileDx = endTileX - startTileX;
	const int tileDz = endTileZ - startTileZ;
	const int pathLength = std::max(std::abs(tileDx), std::abs(tileDz));

	if (pathLength == 0) {
		LOG_DEBUG("BridgeApproachTool: no room for the {} approach at the city edge", label);
		return;
	}

	plan.steepestGradePercent = std::max(
		plan.steepestGradePercent,
		std::abs(endHeight - startHeight) / (static_cast<float>(pathLength) * kTileSizeMetres) * 100.0f);

	LOG_DEBUG("BridgeApproachTool: {} approach ({},{}) -> ({},{}) "
	          "{:.2f}m -> {:.2f}m over {} tiles",
	          label,
	          startTileX, startTileZ,
	          endTileX, endTileZ,
	          startHeight, endHeight, pathLength);

	const bool slopeInX = std::abs(tileDx) >= std::abs(tileDz);
	const float stepX = static_cast<float>(tileDx) / pathLength;
	const float stepZ = static_cast<float>(tileDz) / pathLength;
	const float heightStep = (endHeight - startHeight) / pathLength;

	// Determine if gradient direction matches tile iteration direction
	// When going in -X or -Z, the gradient within each tile needs to be reversed
	const bool reverseGradient = slopeInX ? (tileDx < 0) : (tileDz < 0);

	// Compute refresh bounds
	int minTileX = std::min(startTileX, endTileX);
	int maxTileX = std::max(startTileX, endTileX);
	int minTileZ = std::min(startTileZ, endTileZ);
	int maxTileZ = std::max(startTileZ, endTileZ);

	const auto widthOffsets = BridgeApproachGeometry::GetWidthOffsetBounds(
		BridgeApproachGeometry::GetEffectiveWidthTiles(widthTiles));

	if (slopeInX) {
		minTileZ -= widthOffsets.negativeOffset;
		maxTileZ += widthOffsets.positiveOffset;
	}
	else {
		minTileX -= widthOffsets.negativeOffset;
		maxTileX += widthOffsets.positiveOffset;
	}

	// Grade each tile along the path
	for (auto step = 0; step <= pathLength; ++step) {
		const auto tileX = static_cast<int>(
			std::round(startTileX + stepX * step));
		const auto tileZ = static_cast<int>(
			std::round(startTileZ + stepZ * step));
		const float height = startHeight + heightStep * step;

		// On the final tile suppress the internal gradient so we land
		// exactly on endHeight without overshooting
		const float internalStep = (step == pathLength) ? 0.0f : heightStep;

		PlanTileWidth_(
			plan, tileX, tileZ, height,
			widthTiles, slopeInX,
			internalStep, reverseGradient, useTapering);
	}

	// One tile more on each side: those tiles share the changed vertices.
	plan.refreshRects.emplace_back(
		ClampXToTerrainBounds(minTileX - 1),
		ClampZToTerrainBounds(minTileZ - 1),
		ClampXToTerrainBounds(maxTileX + 2),
		ClampZToTerrainBounds(maxTileZ + 2));
}

void BridgeApproachTool::PlanTileWidth_(
	BridgeApproachPlan& plan,
	int centerTileX, int centerTileZ,
	float baseHeight,
	float widthTiles,
	bool slopeInX,
	float heightStep,
	bool reverseGradient,
	bool useTapering) const {
	const int perpDx = slopeInX ? 0 : 1;
	const int perpDz = slopeInX ? 1 : 0;

	const int effectiveWidth = BridgeApproachGeometry::GetEffectiveWidthTiles(widthTiles);
	const auto widthOffsets = BridgeApproachGeometry::GetWidthOffsetBounds(effectiveWidth);

	// Whole tiles from the middle. An even width has two middle tiles.
	const int taperSteps = (effectiveWidth - 1) / 2;

	for (int offset = -widthOffsets.negativeOffset; offset <= widthOffsets.positiveOffset; ++offset) {
		float influence = 1.0f;
		if (useTapering && taperSteps > 0) {
			const int fromMiddle = effectiveWidth % 2 == 0
				? std::max(-offset, offset - 1)
				: std::abs(offset);
			influence = 1.0f - static_cast<float>(fromMiddle) / static_cast<float>(taperSteps);
		}

		PlanTile_(
			plan,
			centerTileX + perpDx * offset,
			centerTileZ + perpDz * offset,
			baseHeight, influence, slopeInX, heightStep, reverseGradient);
	}
}

void BridgeApproachTool::PlanTile_(
	BridgeApproachPlan& plan,
	const int tileX, const int tileZ,
	const float baseHeight,
	const float influence,
	const bool slopeInX,
	const float heightStep,
	const bool reverseGradient) const {
	if (!IsValidTile(tileX, tileZ)) return;

	plan.tiles.emplace_back(tileX, tileZ);

	Vector3 target[4];

	if (slopeInX) {
		// Slope along X — left and right edges differ in height,
		// top and bottom edges of the tile are level with each other
		const float leftH = reverseGradient ? (baseHeight + heightStep) : baseHeight;
		const float rightH = reverseGradient ? baseHeight : (baseHeight + heightStep);
		target[0] = Vector3(tileX, tileZ, leftH);
		target[1] = Vector3(tileX + 1, tileZ, rightH);
		target[2] = Vector3(tileX, tileZ + 1, leftH);
		target[3] = Vector3(tileX + 1, tileZ + 1, rightH);
	}
	else {
		// Slope along Z — bottom and top edges differ in height
		const float bottomH = reverseGradient ? (baseHeight + heightStep) : baseHeight;
		const float topH = reverseGradient ? baseHeight : (baseHeight + heightStep);
		target[0] = Vector3(tileX, tileZ, bottomH);
		target[1] = Vector3(tileX + 1, tileZ, bottomH);
		target[2] = Vector3(tileX, tileZ + 1, topH);
		target[3] = Vector3(tileX + 1, tileZ + 1, topH);
	}

	for (const auto& corner : target) {
		const int vertexX = static_cast<int>(corner.x);
		const int vertexZ = static_cast<int>(corner.z);
		int32_t& index = plan.vertexIndex[static_cast<size_t>(vertexZ) * (plan.tilesX + 1) + vertexX];
		if (index < 0) {
			index = static_cast<int32_t>(plan.vertices.size());
			plan.vertices.push_back(BridgeApproachPlan::VertexDelta{
				.vertexX = vertexX,
				.vertexZ = vertexZ,
				.currentHeight = terrain_->GetAltitudeAtVertex(vertexX, vertexZ),
			});
		}

		// Tiles share vertices. The tile nearest to the middle sets the influence.
		auto& vertex = plan.vertices[static_cast<size_t>(index)];
		vertex.targetHeight = corner.height;
		vertex.influence = std::max(vertex.influence, influence);
	}
}
