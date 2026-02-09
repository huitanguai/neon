namespace ItemCommonUtils
{
    FText GetItemDetailTypeText(EItemDetailType eType)
    {
        switch(eType)
        {
            case EItemDetailType::Small_Weapon: return NeonL10N::GetCodeText("DetailTypeDesc_SmallWeapon");
            case EItemDetailType::Heavy_Weapon: return NeonL10N::GetCodeText("DetailTypeDesc_HeavyWeapon");
            case EItemDetailType::Small_Weapon_Bullet: return NeonL10N::GetCodeText("DetailTypeDesc_Small_Weapon_Bullet");
            case EItemDetailType::Heavy_Weapon_Bullet: return NeonL10N::GetCodeText("DetailTypeDesc_Heavy_Weapon_Bullet");
            case EItemDetailType::Basic_CureHp: return NeonL10N::GetCodeText("DetailTypeDesc_Basic_CureHp");

            default:
                break;
        }
        return FText();
    }

    // 输入 WeaponID 自动生成一组详情条目；值等于0则不生成该条目
    TArray<FItemTipsDetailsData> BuildWeaponDetails(int32 WeaponID)
    {
        TArray<FItemTipsDetailsData> OutArr;
        if(WeaponID <= 0)
        {
            return OutArr;
        }

        // 确认是武器类型
        FTableCfg_Item ItemData = DTConfigUtil::GetItemCfgByID(WeaponID);
        if(ItemData.ItemType != EItemType::Weapon)
        {
            return OutArr;
        }

        // 缓存数据资源
        UNeonShootWeaponDataAsset ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Neon::GetNeonWeaponDataAssetByItemID(WeaponID));
        UNeonRocketDataAsset RocketDataAsset = Cast<UNeonRocketDataAsset>(Neon::GetNeonWeaponDataAssetByItemID(WeaponID));
        auto WeaponCfgData = DTConfigUtil::GetWeaponCfgByID(WeaponID);
        
        // 获取投射物定义，优先使用 RocketID（火箭类型武器）
        UProjectileDefinition GrenadeProjectileDef = nullptr;
        UProjectileFragment_Damage ProjectileFragmentDamage = nullptr;
        bool bIsProjectileWeapon = false;
        
        if(RocketDataAsset != nullptr)
        {
            // 火箭类型武器，使用 RocketID 获取投射物定义
            FName RocketID = RocketDataAsset.GrenadeRegistryID.ItemName;
            GrenadeProjectileDef = DTConfigUtil::GetGrenadeCfgByID(RocketID).GrenadeDefinitionClass.GetDefaultObject();
        }
        
        if(GrenadeProjectileDef != nullptr)
        {
            ProjectileFragmentDamage = Cast<UProjectileFragment_Damage>(GrenadeProjectileDef.FindFragmentByClass(UProjectileFragment_Damage.Get()));
            bIsProjectileWeapon = true;
        }

        float HitDamage = 0.0f;
        if(bIsProjectileWeapon && ProjectileFragmentDamage != nullptr)
        {
            HitDamage = ProjectileFragmentDamage.HitParams.HitBaseDamage;
        }
        else if(ShootWeaponDataAsset != nullptr)
        {
            HitDamage = ShootWeaponDataAsset.Damage;
        }
        
        float ExplosionDamage = 0.0f;
        if(bIsProjectileWeapon && ProjectileFragmentDamage != nullptr)
        {
            ExplosionDamage = ProjectileFragmentDamage.ExplosionParams.BaseDamage;
        }
        else if(ShootWeaponDataAsset != nullptr && ShootWeaponDataAsset.DamageMultiTypeTag.MatchesTag(FGameplayTag::RequestGameplayTag(n"Damage.Hero.Grenade.Default.Inner")))
        {
            ExplosionDamage = ShootWeaponDataAsset.Damage; //爆炸伤害=直击伤害 （这种情况下爆炸伤害显示“ - ”即可）
        }

        int32 MaxMagazine = WeaponCfgData.MagazineSize;
        int32 PenetrationLevel = WeaponCfgData.PenetrationLevel;
        float FireSpeed = (ShootWeaponDataAsset != nullptr && ShootWeaponDataAsset.FireInterVal > 0.0f) ? (60.0f / ShootWeaponDataAsset.FireInterVal) : 0.0f;
        float Recoil = ShootWeaponDataAsset != nullptr ? ShootWeaponDataAsset.MaxRecoilSumY_Rlx : 0.0f;
        float Ergonomics = WeaponCfgData.Ergonomics;

        if(HitDamage != 0.0f)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::HitDamage;
            Data.DetailsNum = FText::AsNumber(Math::RoundToInt(HitDamage), FNumberFormattingOptions());
            OutArr.Add(Data);
        }

        if(ExplosionDamage != 0.0f)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::ExplosionDamage;
            if(ExplosionDamage != HitDamage)
            {
                Data.DetailsNum = FText::AsNumber(Math::RoundToInt(ExplosionDamage), FNumberFormattingOptions());
            }
            else
            {
                Data.DetailsNum = FText::FromString("-");
            }
            OutArr.Add(Data);
        }

        if(MaxMagazine != 0)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::MagazineNum;
            Data.DetailsNum = FText::AsNumber(MaxMagazine, FNumberFormattingOptions());
            OutArr.Add(Data);
        }
        
        if(Recoil != 0.0f)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::Recoil;
            Data.DetailsNum = FText::AsNumber(Math::RoundToInt(Recoil), FNumberFormattingOptions());
            OutArr.Add(Data);
        }

        if(FireSpeed != 0.0f)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::FireSpeed;
            Data.DetailsNum = FText::AsNumber(Math::RoundToInt(FireSpeed), FNumberFormattingOptions());
            OutArr.Add(Data);
        }
    
        if(PenetrationLevel >= 0)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::PenetrationLevel;
            Data.DetailsNum = GetWeaponAttackLevelText(PenetrationLevel);
            OutArr.Add(Data);
        }

        if(Ergonomics != 0.0f)
        {
            FItemTipsDetailsData Data;
            Data.DetailsType = EItemTipsDetailsType::Ergonomics;
            Data.DetailsNum = FText::AsNumber(Math::RoundToInt(Ergonomics), FNumberFormattingOptions());
            OutArr.Add(Data);
        }

        return OutArr;
    }

    FText GetWeaponAttackLevelText(int32 PenetrationLevel)
    {
        if(PenetrationLevel <= 3)
            return NeonL10N::GetCodeText("WeaponDetail_LowPenetration");
        else if(PenetrationLevel <= 7)
            return NeonL10N::GetCodeText("WeaponDetail_MediumPenetration");
        else
            return NeonL10N::GetCodeText("WeaponDetail_HighPenetration");
    }

}