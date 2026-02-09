
class UTalentListItem : UUserWidget
{

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtInfo;

    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
 
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
 
    }

    UFUNCTION()
    void SetData(FText Title)
    {
        TxtInfo.SetText(Title);
    }
     
}