//ABP_CollectItem
class ACollectItem : ALocationActorBase
{
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    int32 Id;

    UPROPERTY()
    bool bHasGet = false;

    UPROPERTY()
    bool bInitData = false;
    
    UPROPERTY()
    UTaskData TaskData;
    


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetActorHiddenInGame(true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
    }

    UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        
        
    }

}