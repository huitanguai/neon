class UBagContainer : UObject
{
    // 背包数据 背包位置：道具数据
    UPROPERTY() 
    TMap<int32, UBackpackItemEntry> BagMap;
    
    // 背包搜索表  道具UID：背包位置
    TMap<int32, int32> BagSearchMap;
    
    // 背包容量
    int32 BagCapacity = 99999;
}