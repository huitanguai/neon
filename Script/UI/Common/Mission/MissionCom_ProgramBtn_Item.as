struct FMO_ProgramBtn_ItemData
{
    UPROPERTY(EditAnywhere)
    FGameplayTag InputTag = GameplayTags::InputTag_Interact_Device_A;
}

class UMissionCom_ProgramBtn_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    private UImage ImgButton;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimPress;

    private FMO_ProgramBtn_ItemData Data;

    void SetData(const FMO_ProgramBtn_ItemData& InData)
    {
        FName TextureKey = FName("T_MissionCom_Btn_A");
        Data = InData;
        
        if(InData.InputTag == GameplayTags::InputTag_Interact_Device_A)
            TextureKey = FName("T_MissionCom_Btn_A");
        else if(InData.InputTag == GameplayTags::InputTag_Interact_Device_D)
            TextureKey = FName("T_MissionCom_Btn_D");
        else if(InData.InputTag == GameplayTags::InputTag_Interact_Device_S)
            TextureKey = FName("T_MissionCom_Btn_S");
        else if(InData.InputTag == GameplayTags::InputTag_Interact_Device_W)
            TextureKey = FName("T_MissionCom_Btn_W");
        else if(InData.InputTag == GameplayTags::InputTag_Interact_Device_Space)
            TextureKey = FName("T_MissionCom_Btn_Space");

        WidgetFunc::SetImageBrushByUIResID(ImgButton, TextureKey);
    }

    void PlayAnimPress()
    {
        PlayAnimation(AnimPress);
    }

    const FMO_ProgramBtn_ItemData& GetData()
    {
        return Data;
    }

    //非主界面调用
    void SetKeyIcon(FGameplayTag InTag = GameplayTags::InputTag_Interact_Device_A)
    {
        FName TextureKey = FName("T_MissionCom_Btn_A");
        if(InTag == GameplayTags::InputTag_Interact_Device_A)
            TextureKey = FName("T_MissionCom_Btn_A");
        else if(InTag == GameplayTags::InputTag_Interact_Device_D)
            TextureKey = FName("T_MissionCom_Btn_D");
        else if(InTag == GameplayTags::InputTag_Interact_Device_S)
            TextureKey = FName("T_MissionCom_Btn_S");
        else if(InTag == GameplayTags::InputTag_Interact_Device_W)
            TextureKey = FName("T_MissionCom_Btn_W");
        else //TODO: if(InData.InputTag == GameplayTags::InputTag_Interact_Device_Space)
            TextureKey = FName("T_MissionCom_Btn_Space");

        WidgetFunc::SetImageBrushByUIResID(ImgButton, TextureKey);
    }
}