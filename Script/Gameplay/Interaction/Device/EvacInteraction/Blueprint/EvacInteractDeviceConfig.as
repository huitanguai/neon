UCLASS(Blueprintable)
class UEvacInteractDeviceConfig : UInteractDeviceCompatibleConfigBase
{
    /** 是否检查玩家数量 */
    UPROPERTY(EditAnywhere, Category="Config|Evac")
    bool bCheckPlayerNum = true;

    UPROPERTY(EditAnywhere, Category="Config|Evac")
    FName EvacRowName = n"Evac";
};