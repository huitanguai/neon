// event void FRoleSkillButtonClicked(URoleSkillButton InBtn);

class UTalentMode : UUserWidget
{
    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_1;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_2;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_3;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_4;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_5; 

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_6;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_7;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_8;

    UPROPERTY(BindWidget)
    private UTalentSubItem WBPTalent_9;

	private TArray<UTalentSubItem> WBPTalentArray;
    private UTalentDataSystem TalentDataSys = nullptr;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        TalentDataSys = UNeonClientSysMgr::Get().TalentDataSys;
        if (!IsValid(TalentDataSys))
		{
			Log("UNeonShopItemWidget::Construct TalentDataSys is null");
            return;
		}
        InitData();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        WBPTalentArray.Empty();
    }

    UFUNCTION()
    void InitData()
    {
        WBPTalentArray.Empty();
        WBPTalentArray.Add(WBPTalent_1);
        WBPTalentArray.Add(WBPTalent_2);
        WBPTalentArray.Add(WBPTalent_3);
        WBPTalentArray.Add(WBPTalent_4);
        WBPTalentArray.Add(WBPTalent_5);
        WBPTalentArray.Add(WBPTalent_6);
        WBPTalentArray.Add(WBPTalent_7);
        WBPTalentArray.Add(WBPTalent_8);
        WBPTalentArray.Add(WBPTalent_9);
        int Index = 0;
        for (auto& TalentData : TalentDataSys.TalentId2TalentData)
        {
            if ( Index < WBPTalentArray.Num())
            {
                WBPTalentArray[Index].SetData(TalentData.GetValue());
                Index = Index + 1;
            }
        }
    }
}