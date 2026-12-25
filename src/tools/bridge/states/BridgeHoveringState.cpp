#include "BridgeHoveringState.hpp"

#include <utils/Logger.h>

#include "cRZBaseString.h"
#include "controls/StatefulDragViewInputControl.hpp"
#include "tools/bridge/BridgeApproachGeometry.hpp"
#include "tools/bridge/BridgeToolSettings.hpp"
#include "viz/BridgeApproachRenderer.hpp"

namespace {
constexpr int32_t kPickHeightKey = 0x48; // H
}

BridgeHoveringState::BridgeHoveringState(
	BridgeToolSettings& settings,
	BridgeApproachRenderer& renderer,
	BridgeDragState& dragState)
	: settings_(settings)
	, renderer_(renderer)
	, dragState_(dragState)
{
}

void BridgeHoveringState::OnEnter(StatefulDragViewInputControl& ctrl) {
	ctrl.ClearSelections();
	renderer_.ClearAll();

	UpdateHintText_(ctrl, 0);
	LOG_DEBUG("BridgeHoveringState::OnEnter");
}

void BridgeHoveringState::OnExit(StatefulDragViewInputControl& ctrl) {
	ctrl.ClearSelections();
	ctrl.ClearCursorText(StatefulDragViewInputControl::kPrimaryCursorSlot);
}

bool BridgeHoveringState::OnMouseMove(StatefulDragViewInputControl& ctrl, const int32_t x, const int32_t z, const uint32_t mod) {
	UpdateHoverSelection_(ctrl, x, z);
	UpdateHintText_(ctrl, mod);
	return true;
}

bool BridgeHoveringState::OnMouseDownL(StatefulDragViewInputControl& ctrl, int32_t x, int32_t z, uint32_t mod) {
	int32_t tileX, tileZ;
	if (!ctrl.ScreenToTile(x, z, tileX, tileZ)) return false;

	dragState_.startX = tileX;
	dragState_.startZ = tileZ;
	dragState_.currentX = tileX;
	dragState_.currentZ = tileZ;

	ctrl.TransitionTo(ControlStateId::Selecting);
	return true;
}

bool BridgeHoveringState::OnMouseWheel(StatefulDragViewInputControl& ctrl, int32_t x, int32_t z, uint32_t mod, int32_t delta) {
	const auto param = settings_.parameters.FindByModifiers(mod);
	if (!param.has_value()) return false;
	param->AdjustByDelta(delta);
	UpdateHintText_(ctrl, mod);
	return true;
}

bool BridgeHoveringState::OnKeyDown(StatefulDragViewInputControl& ctrl, int32_t vk, uint32_t mod) {
	if (vk == 0x1B) { // VK_ESCAPE
		ctrl.Close();
		return true;
	}

	if (vk == kPickHeightKey && dragState_.hoverX >= 0) {
		settings_.height.value = BridgeApproachGeometry::SampleTileAverageHeight(
			ctrl.GetTerrain(), dragState_.hoverX, dragState_.hoverZ);
		settings_.height.Validate();
		UpdateHintText_(ctrl, mod);
		return true;
	}

	UpdateHintText_(ctrl, mod);
	return false;
}

void BridgeHoveringState::UpdateHintText_(StatefulDragViewInputControl& ctrl, uint32_t modifiers) const {
	const std::string hint = "Drag to set bridge span and width\n"
		+ settings_.parameters.BuildHintText(modifiers)
		+ "\nH: take height from this tile";
	const cRZBaseString body(hint.c_str());
	const cRZBaseString title("Bridge Builder");
	ctrl.SetCursorText(StatefulDragViewInputControl::kPrimaryCursorSlot, title, body);
}

void BridgeHoveringState::UpdateHoverSelection_(
	StatefulDragViewInputControl& ctrl,
	const int32_t x,
	const int32_t z) const {
	int32_t tileX = 0;
	int32_t tileZ = 0;
	if (!ctrl.ScreenToTile(x, z, tileX, tileZ)) {
		ctrl.ClearSelections();
		renderer_.ClearHoverTile();
		dragState_.hoverX = -1;
		dragState_.hoverZ = -1;
		return;
	}
	dragState_.hoverX = tileX;
	dragState_.hoverZ = tileZ;

	(void)ctrl.MarkSelected(
		tileX,
		tileZ,
		tileX,
		tileZ,
		cISTETerrain::eHilightColorType::Blue,
		true);
	renderer_.ShowHoverTile(ctrl.GetTerrain(), tileX, tileZ);
}
