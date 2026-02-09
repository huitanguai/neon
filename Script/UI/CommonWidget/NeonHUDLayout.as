class UNeonHUDLayout_as : ULyraHUDLayout
{
    UFUNCTION(BlueprintCallable)
    void OnWidgetRemovedAfterUnregister(UUserWidget Widget, UObject DataItem, FGameplayTag SlotTag)
    {
        UNeonSkillCDWidgetBase SkillWidget = Cast<UNeonSkillCDWidgetBase>(Widget);
        if (IsValid(SkillWidget))
        {
            SkillWidget.UnInitSkillCDWidget(SlotTag);
        }
    }

    // Used by ExetnsionPoint_SkillQ, E or Z
    // Init SkillWidget Info
    UFUNCTION(BlueprintCallable)
    void ConfigureWidgetAfterRegister(UUserWidget Widget, UObject DataItem, FGameplayTag SlotTag)
    {
        UNeonSkillCDWidgetBase SkillWidget = Cast<UNeonSkillCDWidgetBase>(Widget);
        if (IsValid(SkillWidget))
        {
            SkillWidget.InitSkillCDWidget(SlotTag);
            Log(f"ConfigureWidgetAfterRegister SlotTag:{SlotTag}");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnActivated()
    {
        Log("UNeonHUDLayout_as OnActivated!");
    }

	UFUNCTION(BlueprintOverride)
	void OnDeactivated()
	{
       Log("UNeonHUDLayout_as OnDeactivated!");
    }
};