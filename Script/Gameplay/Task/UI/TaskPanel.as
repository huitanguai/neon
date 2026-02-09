UCLASS()
class UTaskpanel : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UVerticalBox VBox_MainMission;

    UPROPERTY(BindWidget)
    UVerticalBox VBox_BranchMission;

    UPROPERTY(BindWidget)
    UNeonMiniMapUserWidget WBP_Map_MiniMap;

    UPROPERTY(BindWidget)
    UPlayerStatusTips WBP_TIps_StatusList;

    UPROPERTY()
    TSubclassOf<UTaskMainItem> MainMissionItemClass;

    UPROPERTY()
    TSubclassOf<UTaskBranchItem> BranchMissionItemClass;


}