enum EItemTipsDetailsType
{
    None,
    Currency,   // 货币
    MagazineNum,    // 弹容量
    PenetrationLevel,  // 穿透等级
    FireSpeed,  // 射速
    HitDamage,   // 直击伤害
    ExplosionDamage, // 爆炸伤害
    Recoil,  // 后坐力
    Ergonomics, // 人机工效
    DepotOwned, // 仓库拥有
    Carried,    // 当前携带
    Durable, // 耐久度
}

struct FItemTipsDetailsData
{
    EItemTipsDetailsType DetailsType = EItemTipsDetailsType::None;
    FName IconResID;
    FText DetailsTitle;
    FText DetailsNum;

    void BindIconAndTitle()
    {
        switch(DetailsType)
        {
            case EItemTipsDetailsType::Currency:
                IconResID = n"T_Currency";
                DetailsTitle = DTConfigUtil::GetItemCfgByID(DTConfigUtil::CommonMoneyItemCfgID).Name;
                break;
            case EItemTipsDetailsType::MagazineNum:
                IconResID = n"T_ItemFeature_Magazine";
                DetailsTitle = NeonL10N::GetCodeText("MagazineNum");
                break;
            case EItemTipsDetailsType::PenetrationLevel:
                IconResID = n"T_ItemFeature_Armor";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_PenetrationLevel");
                break;
            case EItemTipsDetailsType::FireSpeed:
                IconResID = n"T_ItemFeature_Speed";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_FireSpeed");
                break;
            case EItemTipsDetailsType::HitDamage:
                IconResID = n"T_ItemFeature_Harm";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_HitDamage");
                break;
            case EItemTipsDetailsType::ExplosionDamage:
                IconResID = n"T_ItemFeature_Harm";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_ExplosionDamage");
                break;
            case EItemTipsDetailsType::Recoil:
                IconResID = n"T_ItemFeature_Recoil";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_Recoil");
                break;
            case EItemTipsDetailsType::Ergonomics:
                IconResID = n"T_ItemFeature_Magazine";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_Ergonomics");
                break;
            case EItemTipsDetailsType::Durable:
                IconResID = n"T_ItemFeature_Durable";
                DetailsTitle = NeonL10N::GetCodeText("WeaponDetail_Durable");
                break;
            case EItemTipsDetailsType::DepotOwned:
                IconResID = n"T_ItemFeature_Armory";
                DetailsTitle = NeonL10N::GetCodeText("Depot_Owned");
                break;
            case EItemTipsDetailsType::Carried:
                IconResID = n"T_ItemFeature_Bag";
                DetailsTitle = NeonL10N::GetCodeText("Carried");
                break;
            default:
                break;
        }
    }
}

class UItemTipsDetails : UUserWidget
{
    UPROPERTY(BindWidget)
    UImage ImgIcon;
    UPROPERTY(BindWidget)
    UTextBlock TxtDetailsTitle;
    UPROPERTY(BindWidget)
    URichTextBox TxtDetailsNum;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        
    }

    UFUNCTION()
    void SetData(const FItemTipsDetailsData&in InDetailsData)
    {
        if(!IsValid(ImgIcon) || !IsValid(TxtDetailsTitle) || !IsValid(TxtDetailsNum))
        {
            return;
        }

        FItemTipsDetailsData DetailsData = InDetailsData;
        DetailsData.BindIconAndTitle();
        
        WidgetFunc::SetImageBrushByUIResID(ImgIcon, DetailsData.IconResID);
        TxtDetailsTitle.SetText(DetailsData.DetailsTitle);
        TxtDetailsNum.SetText(DetailsData.DetailsNum);
    }
}