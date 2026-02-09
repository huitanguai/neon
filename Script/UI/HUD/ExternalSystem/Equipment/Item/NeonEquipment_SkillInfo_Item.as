class UNeonEquipment_SkillInfo_Item : UUserWidget
{

//region REGION 控件绑定

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtSkillName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtSkillType;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtSkillInfo;

    UPROPERTY(BindWidget)
    UImage ImgIconSkill;

	UPROPERTY(BindWidget)
	UOverlay FrameBtnTips;

//endregion REGION 控件绑定

	//角色数据子系统
    private UNeonCharDataSubSystem CharDataSys;

	int32 SkillID = 0;
	FText SkillType;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
		CharDataSys = UNeonClientSysMgr::Get().NeonCharDataSys;
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {

    }

    void SetData(int32 InSkillID, FText InSkillType)
    {
        if (InSkillID > 0)
		{
			SkillID = InSkillID;
			SkillType = InSkillType;

			SetVisibility(ESlateVisibility::SelfHitTestInvisible);

			auto SkillCfg = DTConfigUtil::GetNormalSkillCfgByID(InSkillID);
			auto ItemCfg = DTConfigUtil::GetItemCfgByID(InSkillID);
			SetSkillInfo(ItemCfg.Name, SkillType, ItemCfg.DetailedDesc, SkillCfg.SkillCommonData.SkillIcon); // 技能名称和描述读物品表
		}
		else
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
    }

    private void SetSkillInfo(FText InSkillName, FText InSkillType, FText InSkillDesc, TSoftObjectPtr<UTexture2D> InSkillIcon)
	{
		TxtSkillName.SetText(InSkillName);

		TxtSkillType.SetText(InSkillType);

		TxtSkillInfo.SetText(InSkillDesc);

		ImgIconSkill.SetBrushFromSoftTexture(InSkillIcon);
	}

}