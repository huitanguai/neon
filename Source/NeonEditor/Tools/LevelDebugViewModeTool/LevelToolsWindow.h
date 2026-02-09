#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "NavMesh/RecastNavMesh.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
#include "DebugViewModeHelpers.h"

class SWidgetSwitcher;

UENUM(BlueprintType)
enum class ENavMeshMode : uint8
{
    NavigationDetection UMETA(DisplayName = "Navigation Detection"),
    CollisionDetection UMETA(DisplayName = "Collision Detection"),
    CollisionDrawing UMETA(DisplayName = "Collision Drawing"),
    ShowGround UMETA(DisplayName = "Show Ground"),
    TerrainDetection UMETA(DisplayName = "Terrain Detection")
};

struct FRecastNavMeshData
{
    FString NavMeshName;
    FString NavMeshPath;
    ARecastNavMesh* NavMeshPtr;
    bool bEnableDrawing;

    FRecastNavMeshData(ARecastNavMesh* InNavMesh)
    {
        if (InNavMesh)
        {
            NavMeshName = InNavMesh->GetName();
            NavMeshPath = InNavMesh->GetPathName();
            NavMeshPtr = InNavMesh;
            bEnableDrawing = InNavMesh->IsDrawingEnabled();
        }
        else
        {
            bEnableDrawing = false;
        }
    }
};

class SLevelToolsWindow;

namespace LevelToolsWindowInternal
{
struct FSubTabInfo
{
	using FBuilder = TSharedRef<SWidget>(SLevelToolsWindow::*)();
	using FWidgetPtr = TSharedPtr<SWidget> SLevelToolsWindow::*;
	FString Title;
	ENavMeshMode Mode;
	FBuilder Builder;
	FWidgetPtr WidgetPtr;
	EViewModeIndex ViewMode;
	bool           bToggleViewMode = false;
};
}

class NEONEDITOR_API SLevelToolsWindow : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SLevelToolsWindow) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    static void ShowWindow();
    void SetParentWindow(TSharedPtr<SWindow> Parent)
    {
        ParentWindow = Parent;
    }

private:
    FReply OnModeButtonClicked(ENavMeshMode NewMode) const;

    void UpdateModeUI() const;

    void RefreshNavMeshList();
    TSharedRef<ITableRow> OnGenerateNavMeshRow(
        TSharedPtr<FRecastNavMeshData> InData,
        const TSharedRef<STableViewBase>& OwnerTable
    );
    void ToggleDrawingEnabled(TSharedPtr<FRecastNavMeshData> InData, bool bEnable);
    ECheckBoxState IsDrawingEnabled(TSharedPtr<FRecastNavMeshData> InData) const;

    TSharedRef<SWidget> CreateNavigationDetectionPanel();
    TSharedRef<SWidget> CreateCollisionDetectionPanel();
    TSharedRef<SWidget> CreateCollisionDrawingPanel();
    TSharedRef<SWidget> CreateShowGroundPanel();
    TSharedRef<SWidget> CreateTerrainDetectionPanel();

    ENavMeshMode CurrentMode = ENavMeshMode::NavigationDetection;

    TArray<TSharedPtr<FRecastNavMeshData>> NavMeshDataSource;
    TSharedPtr<SListView<TSharedPtr<FRecastNavMeshData>>> NavMeshListView;

    TSharedPtr<SWidget> NavigationDetectionPanel;
    TSharedPtr<SWidget> CollisionDetectionPanel;
    TSharedPtr<SWidget> CollisionDrawingPanel;
    TSharedPtr<SWidget> ShowGroundPanel;
    TSharedPtr<SWidget> TerrainDetectionPanel;

    TSharedPtr<SWidgetSwitcher> SwitcherRoot;
    TSharedPtr<SBox> ModeContentWidget;
    TSharedPtr<SWindow> ParentWindow;
    TSharedPtr<SHorizontalBox> HeaderButtons;

    FText GetDetectionStatusText() const;

    void EnableTopmostWindow(bool bTopMost) const;

    void ButtonsAddNaniteButton(TSharedPtr<SHorizontalBox>& Buttons);
    void ButtonsAddTopmostButton(TSharedPtr<SHorizontalBox>& Buttons) const;

    void ExecuteConsoleCommand(const FString& Command);
    TArray<LevelToolsWindowInternal::FSubTabInfo> SubTabs;

    static FSlateColor GetSwitcherButtonColor(const TSharedPtr<SWidgetSwitcher>& Switcher, ENavMeshMode Mode);
};
