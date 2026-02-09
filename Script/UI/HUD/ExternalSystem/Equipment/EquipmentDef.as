enum EQuipmentVerifyPopupFrom
{
    None,
    BagEsc,
    BagSpace,
    EquipSlotESC,
    EquipCompleteBtn,
}

enum EQuipmentInCartFrom //预购车订单来源
{
    All,
    EquipmentSlot, //装备槽位
    CombatPreBag, //装备背包
}

enum EItemQuantityFrom //数量选择来源
{
    EquipmentSlot, //装备槽位
    CombatPreBag,  //装备背包
}

struct FInCartItem
{
    EQuipmentInCartFrom InCartFrom;
    int32 Count;
    int32 SlotID = 0;
}

USTRUCT()
struct FQuantityItemData 
{
    UPROPERTY()
    int32 ItemCfgId;
    UPROPERTY()
    FText ItemName;
    UPROPERTY()
    int32 CurHoldNum;
    UPROPERTY()
    int32 MaxHoldNum;
    UPROPERTY()
    int32 CurCarryNum;
    UPROPERTY()
    int32 MaxCarryNum;
    UPROPERTY()
    int32 ItemPrice;
    UPROPERTY()
    int32 WeaponID = 0; //当前子弹对应的武器ID，仅用于计算子弹转换率
}

struct FPurchaseItemData
{
	int32 GoodID;
	int32 ShopID;
	int32 Count;

	FPurchaseItemData(int32 InGoodID, int32 InShopID, int32 InCount)
	{
		GoodID = InGoodID;
		ShopID = InShopID;
		Count = InCount;
	}
}

struct FNPCConfigurationData
{
	int32 NPCID;
	FText NPCName;
	FName NPCSmallIcon;
	FName NPCLargeIcon;

	FNPCConfigurationData(int32 InNPCID, FText InNPCName, FName InNPCSmallIcon, FName InNPCLargeIcon)
	{
		NPCID = InNPCID;
		NPCName = InNPCName;
		NPCSmallIcon = InNPCSmallIcon;
        NPCLargeIcon = InNPCLargeIcon;
	}
}

struct FNeonWeaponBulletInfo
{
    int32 WeaponCfgID;
    TMap<int32,float32> BulletBoxConversionRatio;
    int32 MaxDurability;
};