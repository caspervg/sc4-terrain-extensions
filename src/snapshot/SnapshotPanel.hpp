#pragma once
#include <functional>
#include <optional>
#include <string>
#include <chrono>

#include "public/ImGuiPanel.h"

class SnapshotManager;
class SnapshotPreviewRenderer;
class cISTETerrain;

class SnapshotPanel final : public ImGuiPanel {
public:
    using PartialRestoreCallback = std::function<void(uint32_t snapshotId)>;
    using CloseCallback = std::function<void()>;
    using DeferredAction = std::function<void()>;

    SnapshotPanel(SnapshotManager& mgr,
                  cISTETerrain* terrain,
                  SnapshotPreviewRenderer& renderer,
                  PartialRestoreCallback onPartialRestore,
                  CloseCallback onClose);

    void OnRender() override;
    void OnUpdate() override;

    void SetTerrain(cISTETerrain* terrain) { terrain_ = terrain; }

    static constexpr uint32_t kPanelId = 0x7E5A9B01;

private:
    void RenderCaptureSection_();
    void RenderSnapshotList_();
    void RenderSnapshotActions_(int index);
    void UpdatePreview_(uint32_t snapshotId);
    void DeferAction_(DeferredAction action);
    std::string FormatTimestamp_(const std::chrono::system_clock::time_point& tp) const;

    SnapshotManager& mgr_;
    cISTETerrain* terrain_;
    SnapshotPreviewRenderer& renderer_;
    PartialRestoreCallback onPartialRestore_;
    CloseCallback onClose_;

    char nameBuffer_[64]{};
    char descBuffer_[128]{};
    uint32_t confirmDeleteId_ = 0;
    uint32_t confirmRestoreId_ = 0;

    std::optional<DeferredAction> pendingAction_;
};
