class UItemBase : UNeonCommonUserWidgetBase
{
    UPROPERTY()
    AActor OwnerActor = nullptr;

    UFUNCTION()
    void SetOwnerActor(AActor InOwnerActor)
    {
        OwnerActor = InOwnerActor;
    }

    UFUNCTION(BlueprintEvent)
    void SetBuoyInfo(FBuoyData BuoyInfo)
    {
        
    }

    UFUNCTION()
    void SetItemLen(float InDis)
    {
        
    }
    UFUNCTION(BlueprintEvent)
    void SetIemIcon(UTexture2D InIcon)
    {

    }
}