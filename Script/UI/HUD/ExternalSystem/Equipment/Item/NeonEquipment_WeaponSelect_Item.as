event void FEquipWeaponClickEvent(UNeonEquipment_WeaponSelect_Item InWidget, bool InIsWeapon);
class UNeonEquipment_WeaponSelect_Item : UUserWidget
{

//region REGION 绑定控件
    UPROPERTY(BindWidget)
    private UButton BtnWeapon;
    UPROPERTY(BindWidget)
    private UButton BtnBullet;
    UPROPERTY(BindWidget)
    private UImage ImgIconWeapon;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet01;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet02;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet03;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet01;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet02;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet03;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtName;

    UPROPERTY(BindWidgetAnim)
    private UWidgetAnimation AnimSelectWeapon;

    UPROPERTY(BindWidgetAnim)
    private UWidgetAnimation AnimSelectButton;
//endregion REGION 绑定控件

//region REGION PROPERTY
    private UNeonEquipmentSubsystem EquipSys;

    FEquipWeaponClickEvent OnWeaponClick;

    int32 SlotID;
    int32 BulletSlotID1;
    int32 BulletSlotID2;
    int32 BulletSlotID3;
//endregion REGION PROPERTY

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        EquipSys = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(EquipSys))
        {
            Log(" UNeonEquipment_WeaponSelect_Item::Construct EquipSys Is InValid");
            return;
        }

        BtnWeapon.OnClicked.AddUFunction(this, n"OnBtnWeaponClicked");
        BtnBullet.OnClicked.AddUFunction(this, n"OnBtnBulletClicked");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnWeapon.OnClicked.Unbind(this, n"OnBtnWeaponClicked");
        BtnBullet.OnClicked.Unbind(this, n"OnBtnBulletClicked");

        EquipSys = nullptr;
    }

    UFUNCTION()
    void OnBtnWeaponClicked()
    {
        Log("UNeonEquipment_WeaponSelect_Item OnBtnWeaponClicked");
        OnWeaponClick.Broadcast(this, true);
    }

    UFUNCTION()
    void OnBtnBulletClicked()
    {
        Log("UNeonEquipment_WeaponSelect_Item OnBtnBulletClicked");
        OnWeaponClick.Broadcast(this, false);
    }
        

    void SetData(int32 InItemID, bool InIsSmallWeapon)
    {
        SlotID = InIsSmallWeapon ? EquipSys.SmallWeaponSlotID : EquipSys.HeavyWeaponSlotID;
        BulletSlotID1 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL1SlotID : EquipSys.HeavyWeaponBulletL1SlotID;
        BulletSlotID2 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL2SlotID : EquipSys.HeavyWeaponBulletL2SlotID;
        BulletSlotID3 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL3SlotID : EquipSys.HeavyWeaponBulletL3SlotID;

        SetSlotInfo(EquipSys.GetLocalSlotItemInfoBySlotID(SlotID), ImgIconWeapon, nullptr);

        FSlotItemInfo BulletSlotInfo1 = EquipSys.GetAllSlotItemInfoBySlotID(BulletSlotID1);
        SetSlotInfo(BulletSlotInfo1, ImgIconBullet01, TxtNumBullet01); 

        FSlotItemInfo BulletSlotInfo2 = EquipSys.GetAllSlotItemInfoBySlotID(BulletSlotID2);   
        SetSlotInfo(BulletSlotInfo2, ImgIconBullet02, TxtNumBullet02);  

        FSlotItemInfo BulletSlotInfo3 = EquipSys.GetAllSlotItemInfoBySlotID(BulletSlotID3);   
        SetSlotInfo(BulletSlotInfo3, ImgIconBullet03, TxtNumBullet03); 

    }

    private void SetSlotInfo(FSlotItemInfo InSlotItemInfo, UImage InImgIconType, UCommonTextBlock InTxtNumBullet)
    {
        Log(f"UNeonEquipment_WeaponSelect_Item::SetSlotInfo SlotID: {InSlotItemInfo.SlotID}, ItemID: {InSlotItemInfo.ItemID}, Count: {InSlotItemInfo.Count}");
        FTableCfg_Item ItemCfg = EquipSys.GetItemCfgByItemID(InSlotItemInfo.ItemID);
        if(IsValid(InImgIconType))
        {
            if(InSlotItemInfo.SlotID == EquipSys.SmallWeaponSlotID || InSlotItemInfo.SlotID == EquipSys.HeavyWeaponSlotID)
                WidgetFunc::SetImageBrushByUIResID(InImgIconType, ItemCfg.SmallIcon);
            else
                WidgetFunc::SetImageBrushByUIResID(InImgIconType, SlotID == EquipSys.SmallWeaponSlotID ? n"T_Com_Icon_BulletType01" : n"T_Com_Icon_BulletType02");
        }
        if(IsValid(InTxtNumBullet))
        {
            InTxtNumBullet.SetText(Text::Conv_IntToText(InSlotItemInfo.Count <= 0 ? 0 : InSlotItemInfo.Count));
        }

        //设置武器名称
        if(InTxtNumBullet == nullptr)
        {
            if(IsValid(TxtName))
            {
                TxtName.SetText(ItemCfg.Name);
            }
        }
    }

    void ResetItemSelectState(bool bIsWeapon)
    {
        if(bIsWeapon)
        {
            PlayAnimation(AnimSelectWeapon, 0.01f, 1.f, EUMGSequencePlayMode::Reverse, 5.f);
        }
        else
        {
            PlayAnimation(AnimSelectButton, 0.01f, 1.f, EUMGSequencePlayMode::Reverse, 5.f);
        }
    }

    void PlaySelectAnimation(bool bIsWeapon)
    {
        if(bIsWeapon)
        {
            PlayAnimation(AnimSelectWeapon);
        }
        else
        {
            PlayAnimation(AnimSelectButton);
        }
    }

}