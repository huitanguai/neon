// 生产系统列表项数据（供 UComWeaponGridItem 及详情面板使用，不依赖 FWeaponData）
struct FProductionGridItemData
{
    bool bHasBlueprint = false; // 是否已拥有图纸
    bool bUnlocked = false; // 是否已解锁
    bool bIsTracking = false; // 是否已追踪
    
    int32 ItemCfgID = 0;         // 物品配置 ID（表行 ItemID）
    int64 ItemUUID = 0;         // 物品 UUID
    int32 SortId = 0;            // 排序权重（来自配置，用于列表排序）
    int32 QualityLevel = 0;      // 物品品质等级（用于列表排序：解锁状态 > 品质 > ItemCfgID）
    int32 HoldingCount = 0;      // 物品持有数量

    // 排序规则：解锁状态（已解锁在前）> 物品品质（高在前）> 物品ID（升序）
    int opCmp(const FProductionGridItemData& Other) const
    {
        if (bUnlocked != Other.bUnlocked)
        {
            return bUnlocked ? -1 : 1; // 已解锁在前
        }
        if (bHasBlueprint != Other.bHasBlueprint)
        {
            return bHasBlueprint ? -1 : 1; // 已拥有图纸在前
        }
        if (QualityLevel != Other.QualityLevel)
        {
            return QualityLevel > Other.QualityLevel ? -1 : 1; // 品质高在前
        }
        if (ItemCfgID != Other.ItemCfgID)
        {
            return ItemCfgID < Other.ItemCfgID ? -1 : 1; // ItemCfgID 升序
        }
        return 0;
    }
}