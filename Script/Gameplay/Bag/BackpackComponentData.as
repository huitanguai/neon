// 背包道具改变消息
USTRUCT()
struct FBackpackItemChangeMessage
{
    //  唯一ID
    UPROPERTY()
    int32 UID = 0;

    // 道具配置ID
    UPROPERTY()
    int32 ItemID = 0;

    // 改变后的数量
	UPROPERTY()
    int32 NewCount = 0;

    // 增量
    UPROPERTY()
    int32 Delta = 0;

    // 移动后的位置
    int32 SlotIndex = -1;

    // 道具所属背包类型
    EItemSourceType ItemSourceType = EItemSourceType::None;

    //背包组件
    UPROPERTY()
    UBackpackComponent  BackpackComponent;
    
    // 本次改变的原因
    UPROPERTY()
    EInventoryChangeReason CurChangeReason = EInventoryChangeReason::None;
};

USTRUCT()
struct FGrenadeToBagMessage
{
    UPROPERTY()
    AActor Instigator;
    
    // 道具配置ID
    UPROPERTY()
    int32 ItemID = 0;

    //背包组件
    UPROPERTY()
    UBackpackComponent BackpackComponent;

};