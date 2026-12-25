#include "SnapshotPanel.hpp"

#include "imgui.h"
#include "SnapshotManager.hpp"
#include "SnapshotPreviewRenderer.hpp"
#include "cISTETerrain.h"
#include "utils/Logger.h"

#include <ctime>

SnapshotPanel::SnapshotPanel(
	SnapshotManager& mgr,
	cISTETerrain* terrain,
	SnapshotPreviewRenderer& renderer,
	PartialRestoreCallback onPartialRestore,
	CloseCallback onClose)
	: mgr_(mgr)
	, terrain_(terrain)
	, renderer_(renderer)
	, onPartialRestore_(std::move(onPartialRestore))
	, onClose_(std::move(onClose))
{
}

void SnapshotPanel::OnUpdate() {
	if (pendingAction_) {
		auto action = std::move(*pendingAction_);
		pendingAction_.reset();
		action();
	}
}

void SnapshotPanel::OnRender() {
	ImGui::SetNextWindowSize(ImVec2(280, 0), ImGuiCond_FirstUseEver);

	bool open = true;
	const bool expanded = ImGui::Begin("Snapshots", &open, ImGuiWindowFlags_AlwaysAutoResize);
	if (!open) {
		DeferAction_(onClose_);
	}
	if (!expanded) {
		ImGui::End();
		return;
	}

	RenderCaptureSection_();
	RenderSnapshotList_();

	ImGui::End();
}

void SnapshotPanel::RenderCaptureSection_() {
	ImGui::PushItemWidth(160);
	ImGui::InputTextWithHint("##name", "Name", nameBuffer_, sizeof(nameBuffer_));
	ImGui::PopItemWidth();
	ImGui::SameLine();

	const bool canCapture = terrain_ && nameBuffer_[0] != '\0' && mgr_.HasRoom();
	if (!canCapture) ImGui::BeginDisabled();
	if (ImGui::Button("Save")) {
		if (mgr_.Capture(terrain_, nameBuffer_, descBuffer_)) {
			nameBuffer_[0] = '\0';
			descBuffer_[0] = '\0';
		}
	}
	if (!canCapture) ImGui::EndDisabled();

	ImGui::SameLine();
	ImGui::TextDisabled("%zu/%zu", mgr_.Count(), SnapshotManager::kMaxSnapshots);
	if (!mgr_.HasRoom()) {
		ImGui::TextUnformatted("The list is full. Delete a snapshot to save more.");
	}

	ImGui::PushItemWidth(260);
	ImGui::InputTextWithHint("##desc", "Description (optional)", descBuffer_, sizeof(descBuffer_));
	ImGui::PopItemWidth();

	bool autoCapture = mgr_.IsAutoCaptureEnabled();
	if (ImGui::Checkbox("Auto-snapshot on tool use", &autoCapture)) {
		mgr_.SetAutoCapture(autoCapture);
	}

	bool terrainAutoCapture = mgr_.IsTerrainAutoCaptureEnabled();
	if (ImGui::Checkbox("Auto-snapshot on terrain changes", &terrainAutoCapture)) {
		mgr_.SetTerrainAutoCapture(terrainAutoCapture);
	}

	ImGui::Separator();
}

void SnapshotPanel::RenderSnapshotList_() {
	if (mgr_.Count() == 0) {
		ImGui::TextDisabled("No snapshots yet.");
		return;
	}

	for (int i = 0; i < static_cast<int>(mgr_.Count()); ++i) {
		ImGui::PushID(static_cast<int>(mgr_.Get(i)->id));
		RenderSnapshotActions_(i);
		ImGui::PopID();
	}
}

void SnapshotPanel::RenderSnapshotActions_(int index) {
	const auto* snap = mgr_.Get(index);
	if (!snap) return;

	const uint32_t id = snap->id;
	const bool isPreview = (mgr_.GetPreviewId() == id);

	// Row: name + time, then action buttons below
	ImGui::TextUnformatted(snap->name.c_str());
	if (!snap->description.empty() && ImGui::IsItemHovered()) {
		ImGui::SetTooltip("%s", snap->description.c_str());
	}
	ImGui::SameLine();
	ImGui::TextDisabled("%s", FormatTimestamp_(snap->timestamp).c_str());

	// Action buttons on one line
	if (isPreview) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.5f, 0.3f, 1.0f));
		if (ImGui::SmallButton("Preview")) {
			mgr_.SetPreviewId(0);
			renderer_.ClearAll();
		}
		ImGui::PopStyleColor();
	} else {
		if (ImGui::SmallButton("Preview")) {
			UpdatePreview_(id);
		}
	}

	ImGui::SameLine();

	if (confirmRestoreId_ == id) {
		ImGui::TextUnformatted("Restore?");
		ImGui::SameLine();
		if (ImGui::SmallButton("Yes")) {
			DeferAction_([this, id]() {
				mgr_.RestoreFull(id, terrain_);
				if (mgr_.GetPreviewId() != 0)
					UpdatePreview_(mgr_.GetPreviewId());
			});
			confirmRestoreId_ = 0;
		}
		ImGui::SameLine();
		if (ImGui::SmallButton("No")) {
			confirmRestoreId_ = 0;
		}
	} else {
		if (ImGui::SmallButton("Restore")) {
			confirmRestoreId_ = id;
			confirmDeleteId_ = 0;
		}
	}

	ImGui::SameLine();

	if (ImGui::SmallButton("Region")) {
		if (onPartialRestore_) {
			DeferAction_([this, id]() {
				onPartialRestore_(id);
			});
		}
	}

	ImGui::SameLine();

	if (confirmDeleteId_ == id) {
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.4f, 0.4f, 1));
		ImGui::TextUnformatted("Delete?");
		ImGui::PopStyleColor();
		ImGui::SameLine();
		if (ImGui::SmallButton("Yes##d")) {
			mgr_.Remove(id);
			confirmDeleteId_ = 0;
			confirmRestoreId_ = 0;
			if (isPreview) {
				renderer_.ClearAll();
			}
		}
		ImGui::SameLine();
		if (ImGui::SmallButton("No##d")) {
			confirmDeleteId_ = 0;
		}
	} else {
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1));
		if (ImGui::SmallButton("Delete")) {
			confirmDeleteId_ = id;
			confirmRestoreId_ = 0;
		}
		ImGui::PopStyleColor();
	}

	if (index < static_cast<int>(mgr_.Count()) - 1)
		ImGui::Separator();
}

void SnapshotPanel::UpdatePreview_(uint32_t snapshotId) {
	mgr_.SetPreviewId(snapshotId);
	const auto* snap = mgr_.GetById(snapshotId);
	if (snap && terrain_) {
		renderer_.Rebuild(*snap, terrain_);
	}
}

void SnapshotPanel::DeferAction_(DeferredAction action) {
	pendingAction_ = std::move(action);
}

std::string SnapshotPanel::FormatTimestamp_(
	const std::chrono::system_clock::time_point& tp) const
{
	const auto time = std::chrono::system_clock::to_time_t(tp);
	std::tm tm{};
	localtime_s(&tm, &time);

	char buf[32];
	std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
	return buf;
}
