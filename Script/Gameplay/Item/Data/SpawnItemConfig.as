// 生成道具表
struct FSpawnItemConfig
{
	//组名
	UPROPERTY(Category = "base")
	FName GroupName = FName("");

    //道具ID对应权重值
	//道具ID：权重值
	UPROPERTY(Category = "base")
    TMap<int32, int32> ItemIDToWeightMap;
};