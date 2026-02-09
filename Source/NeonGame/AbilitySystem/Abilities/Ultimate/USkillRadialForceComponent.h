// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PhysicsEngine/RadialForceComponent.h"
#include "USkillRadialForceComponent.generated.h"


class UCurveFloat;
class ANeonAICharacter;
class UNiagaraSystem;
class UNiagaraComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UUSkillRadialForceComponent : public URadialForceComponent
{
	GENERATED_BODY()

public:


	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	virtual void DestroyComponent(bool bPromoteChildren = false) override;




protected:
	//检测数量上限
	UPROPERTY(BlueprintReadWrite)
	int32 MaxAffectedMonsters = 0;
	//检测AI忽略的等级
	UPROPERTY(BlueprintReadWrite)
	int32 IgnoreAILevelThreshold = 0;
	
	//引力范围内的怪物
	UPROPERTY(BlueprintReadOnly)
	TArray<TObjectPtr<ANeonAICharacter>> ConnectedMonsters;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UCurveFloat> AnchorCurveFloat;
	
	// 暴露给蓝图设置的连接特效资源
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNiagaraSystem> ConnectionVFXSystem;

	// 连接特效中用于设置目标位置的参数名称（例如 "BeamEnd"）
	UPROPERTY(BlueprintReadWrite)
	FName VFXTargetParameterName = FName("BeamEndLocation");

private:
	
	TMap<TWeakObjectPtr<ANeonAICharacter>, UNiagaraComponent*> MonsterConnectionMap;

	// 用于清理无效特效的辅助函数
	void CleanupInvalidConnections(const TSet<TWeakObjectPtr<ANeonAICharacter>>& CurrentFrameMonsters);
	// 辅助函数，安全地移除一个怪物及其特效，并可选地恢复它的回避状态
	void RemoveMonster(TWeakObjectPtr<ANeonAICharacter> MonsterPtr, bool bRestoreAvoidance = false);
	
};
