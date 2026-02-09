

class UStrategicSkillInfoItem : UUserWidget
{
    UPROPERTY(BindWidget) 
    private UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget) 
    private UCommonTextBlock TxtInfo;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    void SetData(FText InSkillTitle, FText InSkillInfo)
    {
        TxtTitle.SetText(InSkillTitle);
        TxtInfo.SetText(InSkillInfo);
    }


    UFUNCTION(BlueprintOverride)
    void Destruct()
    {

    }


}