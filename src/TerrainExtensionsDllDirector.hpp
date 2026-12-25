// src/TerrainExtensionsDllDirector.hpp
#pragma once

#include "cRZMessage2COMDirector.h"
#include "tools/TerrainToolRegistry.hpp"
#include "core/DragToolManager.hpp"
#include "core/FrameTickService.hpp"
#include "viz/OverlayDrawManager.hpp"
#include "viz/TerrainContourRenderer.hpp"
#include "viz/TerrainSlopeRenderer.hpp"
#include "snapshot/SnapshotManager.hpp"
#include "snapshot/SnapshotPreviewRenderer.hpp"

#include <cstdint>
#include <string>

class cIGZMessageServer2;
class cIGZMessage2Standard;
class cIGZCheatCodeManager;
class cIGZImGuiService;
class cIGZS3DCameraService;
class cIGZWorldDrawService;
class cISC4City;
class cISC4View3DWin;
class cIGZWinMgr;
class SnapshotPanel;
class SnapshotDragTool;
class ContourMapTool;
class SlopeMapTool;

class TerrainExtensionsDllDirector final : public cRZMessage2COMDirector {
public:
    TerrainExtensionsDllDirector();
    ~TerrainExtensionsDllDirector() override;

    [[nodiscard]] uint32_t GetDirectorID() const override;
    bool     OnStart(cIGZCOM* pCOM) override;
    bool     DoMessage(cIGZMessage2* pMsg) override;
    bool     PostAppInit() override;
    bool     PostAppShutdown() override;

    bool HandleCustomTerrainCatalogItem(uint32_t itemId, cISC4View3DWin* sourceView3D, bool activateTool);

private:
    void PostCityInit_    (const cIGZMessage2Standard* pMsg);
    void PreCityShutdown_ (cIGZMessage2Standard* pMsg);
    void ProcessCheat_    (cIGZMessage2Standard* pMsg);

    void SetUpCommandTools_(cISC4City* pCity, cISTETerrain* pTerrain);
    void SetUpDragTools_   (cISC4City* pCity, cISC4View3DWin* pView3D);
    void CaptureTerrainSnapshotIfPending_();

    void OnTick_();
    static void RenderContourLabels_(void* pThis);

    void ShowMessageBox_(const std::string& title, const std::string& message) const;
    std::vector<std::string> SplitString_(const std::string& input);

    cIGZCheatCodeManager*  cheatCodeManager_;
    cISC4View3DWin*        view3d_;
    cISC4City*             city_;
    cIGZWinMgr*            winMgr_;
    cIGZMessageServer2*    messageServer_;
    cIGZImGuiService*      imguiService_;
    cIGZS3DCameraService*  cameraService_;
    cIGZWorldDrawService*  worldDrawService_;

    TerrainToolRegistry toolRegistry_;
    DragToolManager     dragToolManager_;
    OverlayDrawManager  overlayDrawManager_;
    TerrainContourRenderer contourRenderer_;
    TerrainSlopeRenderer slopeRenderer_;
    bool                contourOnAtNextCity_{false};
    bool                slopeOnAtNextCity_{false};

    SnapshotManager        snapshotManager_;
    SnapshotPreviewRenderer snapshotRenderer_;
    std::unique_ptr<SnapshotPanel> snapshotPanel_;
    std::unique_ptr<ContourMapTool> contourCommand_;
    std::unique_ptr<SlopeMapTool> slopeCommand_;
    SnapshotDragTool*      snapshotDragTool_{nullptr}; // Owned by dragToolManager_
    bool                   snapshotPanelRegistered_{false};
    bool                   snapshotPanelVisible_{false};
    bool                   contourLabelPanelRegistered_{false};
    FrameTickService       tickService_;
    bool                   tickServiceRegistered_{false};
    bool                   terrainRefreshPending_{false};
    uint32_t               terrainOverlayLastRefreshTick_{0};
    bool                   terrainSnapshotPending_{false};
    uint32_t               terrainAutoSnapshotLastTick_{0};
    uint32_t               terrainAutoSnapshotLastMessageTick_{0};
    uint32_t               terrainAutoSnapshotSequence_{0};
};
