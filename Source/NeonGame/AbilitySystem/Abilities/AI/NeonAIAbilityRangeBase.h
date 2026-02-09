// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAIAbilityBase.h"
#include "NeonAIAbilityRangeBase.generated.h"

class ANeonBehaviorProjectileBase;
struct FProjectileSolution;
class UNiagaraSystem;
class UNiagaraComponent;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIAbilityRangeBase : public UNeonAIAbilityBase
{
	GENERATED_BODY()
public:
	UNeonAIAbilityRangeBase();
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION(BlueprintCallable)
	void SpawnMultiProjectile();
	UFUNCTION(BlueprintCallable)
	void SpawnSingleProjectile();
	UFUNCTION(BlueprintCallable)
	void BeforeSpawnProjectile();
	float AngleBetweenVector(const FVector&From,const FVector&To);
	UFUNCTION(BlueprintCallable)
	bool IsInRangeAngle();
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void SpawnMultiProjectileAfter();
protected:
	UFUNCTION(BlueprintCallable)
	virtual void LaunchProjectile();
	
	// The aim location should be the foot of the target
	void CalculateAndSpawnProjectile(AActor* Target);

	UPROPERTY()
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FName ProjectileSpawnSocket = "Socket_ProjectileSpawn";
	// TODO
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	TSubclassOf<ANeonBehaviorProjectileBase> ProjectileClass;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FName TargetActorKeyName = "TargetActor";

	// During ability activation, the rotation rate might be changed
	FRotator OriginalRotationRate;

	// Target location when the ability activated
	FVector OriginalTargetLocation;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	TArray<TObjectPtr<UAnimMontage>> Montages;

	UFUNCTION(BlueprintCallable)
	UAnimMontage* GetRandomMontage();

	// TODO Pending delete
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FName InSocketName;

	FTimerHandle ProjectileSpawnTimerHandle;

	// 水平面内的最大旋转夹角
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float MaxTurnAngle = 45.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float TurnSpeed = 45.f;

	void UpdateEffectRotation(float DeltaTime);

	FVector CurrentAimingDirection;

	float CalculateAngleBetweenVectorsXY(const FVector& A, const FVector& B) const;
	
	// 最小出射角度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float MinLaunchPitch = 20.0f;

	// 最大出射角度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float MaxLaunchPitch = 40.0f;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void LaunchMultiProjectile();
public:
	/*技能需要的动画，默认随机选取 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	TArray<TObjectPtr<UAnimMontage>> MontageToPlay;
	/** 椭圆长半轴，椭圆长度，越大俯仰角越大 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float ARadius;
	/** 值越小，离玩家越远时，射出pitch越小 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float VelocityWeight;
	/** 椭圆短半轴，越大就覆盖的范围越宽 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float BRadius;

	/** 生成频率 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float TimeSpawn;
	/* 玩家距离过远比率*/
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float DistanceFarRage=2.f;
	/* 玩家距离过近比率*/
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float DistanceCloseRage=1.f;

	/** 玩家当前坐标与技能释放时玩家坐标的比率，值越大越靠近玩家当前坐标 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config", meta=(UIMin="0", UIMax="1", ClampMax="1", ClampMin="0"))
	float AlphaRate;

	/** 通过动画通知触发的Tag */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FGameplayTagContainer EventTags;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	bool IsMulti;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	TSoftClassPtr<AActor>  ProjectileSoftClass;
	/** 追踪范围 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float TraceRange;


	/** Please add a variable description */
	UPROPERTY(EditDefaultsOnly, Category="Default")
	FRotator SpawnRotator;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	FVector CacheALocation;



	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	FVector CacheBLocation;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	float CahcePitch=5.0f;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	float DistanceB;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	float CurrentDistance;
	
	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	FVector CurrentLocationB;
	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	float CacheRate;
	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	FVector SpawnProjectileLocation;
	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	TSubclassOf<AActor> ProjectileBaseClass;

	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNiagaraComponent> CacheNiagara;
	/** 特效和抛体是2种东西，这个主要调整特效俯仰偏移 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float VFXOffet=80.f;
	/** Please add a variable description */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	TObjectPtr<UNiagaraSystem> SystemTemplate_1;

protected:
	// 水平速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float HorizontalVelocity = 800.f;

	// 最大高度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float MaxHeight = 500.f;

	// 限制最小重力
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float MinGravityAllowed = 100.0f;

	// 随机范围内取点半径
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
	float RandomRadius = 100.0f;

	// Based on parameters in the class
	UFUNCTION(BlueprintCallable)
	void CalculateProjectileSolution(FProjectileSolution& OutProjectileSolution, const FVector StartLocation, const FVector EndLocation);

};

inline UAnimMontage* UNeonAIAbilityRangeBase::GetRandomMontage()
{
	if (Montages.Num() == 0)
	{
		K2_EndAbility();
		return nullptr;
	}
	    
	return Montages[FMath::RandRange(0, Montages.Num() - 1)];
}
