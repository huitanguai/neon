// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Decorators/NeonBTDecorator.h"
#include "NeonBTDecorator_CanHitWithProjectile.generated.h"


/**
 * 
 */
UCLASS(DisplayName = "CanHitWithProjectile", Category="NeonAI")		
class NEONGAME_API UNeonBTDecorator_CanHitWithProjectile : public UNeonBTDecorator
{
	GENERATED_BODY()	
	
public:
	UNeonBTDecorator_CanHitWithProjectile();
		
protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector TargetActorKey;

	/*// The launch velocity we want to set
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Launch Velocity"))
	FBlackboardKeySelector LaunchVelocityKey;
	
	// The Gravity Overriden we want to set
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Gravity Overriden"))
	FBlackboardKeySelector GravityOverridenKey;*/

	

	// 生成projectile的socket
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Projectile Spawn Socket"))
	FName ProjectileSpawnSocket = FName("Socket_ProjectileSpawn");
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float ProjectileRadius = 50.f;

	// 水平速度 TODO最大？
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float HorizontalVelocity = 500.f;

	// 最大高度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float MaxHeight = 500.f;

	// 最小出射角度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float MinLaunchAngle = 20.0f;

	// 最大出射角度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float MaxLaunchAngle = 40.0f;

	// 限制最小重力
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	float MinGravityAllowed = 100.0f;

	// 预测轨迹时的碰撞object channel
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
};
