// 枪械模块定义文件

// 枪械数据结构
struct FWeaponData
{
    UPROPERTY()
    UItem ItemData;              // 物品数据
    
    UPROPERTY()
    int32 WeaponCfgID = 0;       // 武器配置ID
    
    UPROPERTY()
    int32 MaxDurability = 0;     // 最大耐久度

    UPROPERTY()
    int32 SortId = 0;            // 排序权重（缓存自配置表）

    // 排序比较函数
    int opCmp(const FWeaponData& Other) const
    {
        // 1. 比较物品状态：已拥有的排在前面 (bIsOwned=true > false)
        if (ItemData.IsValid_() != Other.ItemData.IsValid_())
        {
            return ItemData.IsValid_() ? -1 : 1;
        }
        // 2. 优先比较装备状态：已装备的排在前面 (bIsEquipped=true > false)
        if(ItemData.IsValid_() && Other.ItemData.IsValid_())
        {
            if(ItemData.GetIsEquipped() != Other.ItemData.GetIsEquipped())
            {
                return ItemData.GetIsEquipped() ? -1 : 1;
            }
        }

        // 3. 比较 SortId：小的排在前面 (升序)
        if (SortId != Other.SortId)
        {
            return SortId < Other.SortId ? -1 : 1;
        }
        
        // 4. 兜底：按 ConfigID 排序
        if (WeaponCfgID != Other.WeaponCfgID)
        {
            return WeaponCfgID < Other.WeaponCfgID ? -1 : 1;
        }

        return 0;
    }
}


struct FWeaponPageTabData
{
    UPROPERTY()
    FText TabName;

    UPROPERTY()
    int32 SortId;

    UPROPERTY()
    TArray<int32> ShowWeaponIds;

    UPROPERTY()
    int32 Show;

    UPROPERTY()
    FName TabIcon;

    // 排序比较函数
    int opCmp(const FWeaponPageTabData& Other) const
    {
        if (SortId != Other.SortId)
        {
            return SortId < Other.SortId ? -1 : 1;
        }
        return 0;
    }
}

// 武器属性数据结构
struct FWeaponFeatureData
{
    FString Title;      // 属性名称
    FString Value;      // 属性数值
    bool bShowProgressBar;  // 是否显示进度条
    float32 ProgressPercent; // 进度条百分比
}