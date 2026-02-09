class UNeonLargeMapWidget_Details : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Task;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_TaskInfo;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Coordinate;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_ScanAnim;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget__MainTask> MainTaskItemClass;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget__BranchTask> BranchTaskItemClass;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget__BranchTask> HiveTaskItemClass;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget__BranchTask> RadarBeaconTaskItemClass;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget_Coordinate> CoordinateItemClass;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidgetScanAnimation> ScanAnimationClass;

    UPROPERTY()
    TSubclassOf<UNeonMapDeathContainerWidget> DeathContainerItemClass;

    UPROPERTY()
    TObjectPtr<UAkAudioEvent> MapOpenAudio;

    UPROPERTY()
    TObjectPtr<UAkAudioEvent> MapCloseAudio;

}