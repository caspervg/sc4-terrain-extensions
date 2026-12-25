#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "TerrainSnapshot.hpp"

class cISTETerrain;

class SnapshotManager {
public:
    static constexpr size_t kMaxSnapshots = 10;

    // A snapshot that stays until the player deletes it. Fails when the list is full of such snapshots.
    bool Capture(cISTETerrain* terrain, const std::string& name, const std::string& desc = "");
    // A snapshot that a later one may replace.
    bool CaptureAuto(cISTETerrain* terrain, const std::string& name, const std::string& desc = "");
    // Each restore first takes an automatic snapshot, unless auto-snapshots are off.
    void RestoreFull(uint32_t snapshotId, cISTETerrain* terrain);
    void RestoreRegion(uint32_t snapshotId, cISTETerrain* terrain, int minX, int minZ, int maxX, int maxZ);
    void Remove(uint32_t snapshotId);
    void Clear();

    [[nodiscard]] const TerrainSnapshot* Get(int index) const;
    [[nodiscard]] const TerrainSnapshot* GetById(uint32_t id) const;
    [[nodiscard]] size_t Count() const { return snapshots_.size(); }
    [[nodiscard]] bool IsFull() const { return snapshots_.size() >= kMaxSnapshots; }
    [[nodiscard]] bool HasRoom() const { return !IsFull() || FindReplaceable_() != snapshots_.end(); }
    [[nodiscard]] bool TerrainDiffersFromLatest(cISTETerrain* terrain) const;

    void SetPreviewId(uint32_t snapshotId) { previewId_ = snapshotId; }
    [[nodiscard]] uint32_t GetPreviewId() const { return previewId_; }

    void SetAutoCapture(bool enabled) { autoCapture_ = enabled; }
    [[nodiscard]] bool IsAutoCaptureEnabled() const { return autoCapture_; }

    void SetTerrainAutoCapture(bool enabled) { terrainAutoCapture_ = enabled; }
    [[nodiscard]] bool IsTerrainAutoCaptureEnabled() const { return terrainAutoCapture_; }

private:
    bool Capture_(cISTETerrain* terrain, const std::string& name, const std::string& desc, bool automatic,
                  uint32_t keepId = 0);
    void CaptureBeforeRestore_(cISTETerrain* terrain, uint32_t snapshotId);
    [[nodiscard]] std::vector<TerrainSnapshot>::const_iterator FindReplaceable_(uint32_t keepId = 0) const;

    std::vector<TerrainSnapshot> snapshots_;
    uint32_t nextId_ = 1;
    uint32_t previewId_ = 0; // 0 = no preview
    bool autoCapture_ = true;
    bool terrainAutoCapture_ = false;
};
