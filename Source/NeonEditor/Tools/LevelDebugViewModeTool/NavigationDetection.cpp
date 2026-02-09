#include "NavigationDetection.h"
#include "LevelEditorActions.h"
#include "Settings/LevelEditorMiscSettings.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Utilities/NeonEditorBlueprintLibrary.h"
#include "Widgets/Notifications/SNotificationList.h"

FDateTime UNavigationDetection::CurrentLocalTime = FDateTime::Now();

static FAutoConsoleCommand BuildPathCommand(
    TEXT("r.LevelTools.BuildPath"),
    TEXT("Build path for all levels."),
    FConsoleCommandDelegate::CreateStatic(&UNavigationDetection::BuildPath)
);

static FAutoConsoleCommand ClearPathCommand(
    TEXT("r.LevelTools.ClearPath"),
    TEXT("Clear path for all levels."),
    FConsoleCommandDelegate::CreateStatic(&UNavigationDetection::ClearPath)
);

static FAutoConsoleCommand EnableNavigationAutoUpdateCommand(
    TEXT("r.LevelTools.EnableNavigationAutoUpdate"),
    TEXT("Enable navigation auto update."),
    FConsoleCommandDelegate::CreateStatic(&UNavigationDetection::EnableNavigationAutoUpdate)
);

static FAutoConsoleCommand DisableNavigationAutoUpdateCommand(
    TEXT("r.LevelTools.DisableNavigationAutoUpdate"),
    TEXT("Disable navigation auto update."),
    FConsoleCommandDelegate::CreateStatic(&UNavigationDetection::DisableNavigationAutoUpdate)
);

static FAutoConsoleCommand ShowLastBuildTimeCommand(
    TEXT("r.LevelTools.ShowLastBuildTime"),
    TEXT("Show last build path time."),
    FConsoleCommandDelegate::CreateStatic(&UNavigationDetection::ShowLastBuildTime)
);

void UNavigationDetection::BuildPath()
{
    // prefer World Partition Navigation Build
    UNeonEditorBlueprintLibrary::StartBuildWorldPartitionPaths();
    // FLevelEditorActionCallbacks::BuildPathsOnly_Execute();
    CurrentLocalTime = FDateTime::Now();
}

void UNavigationDetection::ClearPath()
{
    const auto World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return;
    }

    if (World->IsPartitionedWorld())
    {
        UNeonEditorBlueprintLibrary::StartClearWorldPartitionPaths();
    }
    UNeonEditorBlueprintLibrary::StartClearWorldPaths(true);
}

void UNavigationDetection::EnableNavigationAutoUpdate()
{
    ULevelEditorMiscSettings* MiscSettings = GetMutableDefault<ULevelEditorMiscSettings>();

    if (MiscSettings)
    {
        MiscSettings->bNavigationAutoUpdate = true;
        MiscSettings->SaveConfig();

        FWorldContext &EditorContext = GEditor->GetEditorWorldContext();
		FNavigationSystem::SetNavigationAutoUpdateEnabled( MiscSettings->bNavigationAutoUpdate, EditorContext.World()->GetNavigationSystem());
    }
};

void UNavigationDetection::DisableNavigationAutoUpdate()
{
    ULevelEditorMiscSettings* MiscSettings = GetMutableDefault<ULevelEditorMiscSettings>();

    if (MiscSettings)
    {
        MiscSettings->bNavigationAutoUpdate = false;
        MiscSettings->SaveConfig();

        FWorldContext &EditorContext = GEditor->GetEditorWorldContext();
		FNavigationSystem::SetNavigationAutoUpdateEnabled( MiscSettings->bNavigationAutoUpdate, EditorContext.World()->GetNavigationSystem());
    }
};

void UNavigationDetection::ShowLastBuildTime()
{
    FNotificationInfo Info(FText::FromString("Last build path time: " + CurrentLocalTime.ToString()));

    Info.ExpireDuration = 5.0f; 
    Info.bUseThrobber = false;  
    Info.bFireAndForget = true; 

    FSlateNotificationManager::Get().AddNotification(Info);
}