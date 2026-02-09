#pragma once

#include "Engine/TriggerVolume.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"

#include "NeonRestartSpawnVolume.generated.h"

class APawn;
class AAIController;
class UBehaviorTree;
class UBillboardComponent;
class UArrowComponent;

//AI Spawn标记点
UCLASS(Blueprintable, HideCategories = (Rendering, Input, SaveGame, Networking, Replication, Physics, Brush, HLOD))
class ANeonRestartSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ANeonRestartSpawnPoint();

	// 如果生成点上的资源Tag为空，则默认用对应AIVolume的Tag；不为空则使用此Tag生成AI
	UPROPERTY(EditAnywhere, Category = "Spawn")
	FGameplayTag AIAssetTag;
protected:
#if WITH_EDITORONLY_DATA
	/** 编辑器编辑图标 */
	UPROPERTY(VisibleDefaultsOnly, Category = Sprite)
	TObjectPtr<UBillboardComponent> SpriteComponent = nullptr;

	UPROPERTY(VisibleDefaultsOnly)
	TObjectPtr<UArrowComponent> ArrowComponent = nullptr;
#endif
};


//AI Spawn标记区域
UCLASS(ClassGroup = AI, config = NeonAI)
class ANeonRestartSpawnVolume : public ATriggerVolume
{
	GENERATED_UCLASS_BODY()

public:

	UFUNCTION(BlueprintCallable)
	bool GetSpawnLocation(FTransform& OutTransform);

protected:
	virtual void BeginPlay() override;
	// 如果自定义的CustomSpawnPoints列表大于0，则用列表中的点按顺序进行生成(可控制生成位置和朝向)，否则在Volume范围内随机生成
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TArray<TSoftObjectPtr<ANeonRestartSpawnPoint>> CustomSpawnPoints;
};