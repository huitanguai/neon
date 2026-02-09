UCLASS()
class UHallTaskAwardItem:UUserWidget
{
    UPROPERTY(BindWidget)
    UAwardItem WBP_Com_Frame_RewardsGrid;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    UFUNCTION()
    void SetData(int32 M_Index,UBackpackItemEntry M_ItemEntry,EItemFromtype M_FromType = EItemFromtype::TYPE_OTHER, bool bM_ShowTip = false)
    {
        WBP_Com_Frame_RewardsGrid.SetData(M_ItemEntry,M_FromType,bM_ShowTip);
    }

}