//怪物掉落表
struct FMonsterItemDropConfig
{
	//怪物ID
	UPROPERTY(Category = "base")
	int32 TypeId = 0;

    //道具生成组
	UPROPERTY(Category = "base", meta = (Tooltip = "参考表:Game/Gameplay/DataTable/Item/DT_SpawnItemCfg"))
    FName SpawnGroupName = FName("");

	//掉落宝箱ID
	UPROPERTY(Category = "base", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_BoxContainData'"))
    int32 BoxContainID = -1;

	//掉落起点偏移
	UPROPERTY(Category = "Drop")
	FVector DropStartOffset = FVector(0.f, 0.f, 100.f);

	//掉落朝向偏移
	UPROPERTY(Category = "Drop")
	FRotator DropStartDirOffset = FRotator(0.f, 0.f, 0.f);

	//掉落点内径
	UPROPERTY(Category = "Drop")
	float DropInnerRadius = 100.f;

	//掉落点外径
	UPROPERTY(Category = "Drop")
	float DropOuterRadius = 300.f;

	// 重力缩放
	UPROPERTY(Category = "Drop")
	float GravityScale = 3.f;
	
	//初始Z轴速度上限
	UPROPERTY(Category = "Drop")
	float InitVelocityZUpper = 700.f;

	//初始Z轴速度下限
	UPROPERTY(Category = "Drop")
	float InitVelocityZLower = 300.f;
};