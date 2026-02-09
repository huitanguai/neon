struct FStepDesc
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="自动进入"))
    bool bAutoEnter = false;
}

UCLASS(Blueprintable)
class UInteractStepDeviceConfigBase : UDataAsset
{
// #region REGION UI
    UPROPERTY(EditAnywhere, Category = "Config|UI")
    TArray<FMO_ProgressData> UIData;
// #endregion REGION UI

// #region REGION Other
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    TMap<ETaskItemState, int32> StateToStepDic;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    TMap<int32, FStepDesc> StepToDescDic;
// #endregion REGION Other
};