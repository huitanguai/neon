// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "NeonAIActorTypes.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "NeonAIResidueBase.generated.h"

class UAbilitySystemComponent;
struct FActiveGameplayEffectHandle;
class UGameplayEffect;
class UProjectileMovementComponent;
class USphereComponent;
struct FDamageEffectParams;

//效果应用策略    
UENUM(BlueprintType)
enum class EEffectApplicationPolicy : uint8
{
	ApplyOnOverlap             UMETA(ToolTip="开始重叠会触发") ,
	ApplyOnEndOverlap          UMETA(ToolTip="退出重叠会触发，目前没处理"),
	DoNotApply
};

//效果移除策略
UENUM(BlueprintType)
enum class EEffectRemovalPolicy : uint8
{
	RemoveOnEndOverlap          UMETA(ToolTip="离开重叠会移除效果") ,
	DoNotRemove
};
USTRUCT(BlueprintType)
struct FEffectWithPolicy//应用GE的策略  可能有多种
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Applied Effects",meta=(ToolTip="应用策略"))
	EEffectApplicationPolicy EffectApplicationPolicy{ EEffectApplicationPolicy::DoNotApply };
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Applied Effects",meta=(ToolTip="GE配置，未配置就默认Data"))
	TSubclassOf<UGameplayEffect> GameplayEffectClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Applied Effects")
	EEffectRemovalPolicy  InfiniteRemovalPolicy{ EEffectRemovalPolicy::DoNotRemove };
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy",meta=(ToolTip="TeamID不同是否应用该效果"))
	bool bApplyToEnemy{ false };
};
USTRUCT(BlueprintType)
struct FAIResidueData : public FTableRowBase
{
	GENERATED_BODY()
	// 残留范围
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float ResidueRadius = 300.0f;
	//残留时间            
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0",ToolTip="如果配置了GE，这个就不生效"))
	float ResidueTime = 5.0f;
	//残留伤害（每秒）     
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0",ToolTip="如果配置了GE，这个就不生效"))
	float ResidueDamage = 5.0f;
	//残留伤害检测间隔   
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0",ToolTip="如果配置了GE，这个就不生效"))
	float ResiduePeriod = 1.0f;
	
};
//效果Actor类型
UENUM(BlueprintType)
enum class EEffectActorType : uint8
{
	Residue             UMETA(ToolTip="覆盖物，会消失") ,
	Infinite            UMETA(ToolTip="永久，不会消失，类似场地伤害")
};
//AI的抛体后覆盖物       后续可能改为场地陷阱之类的
UCLASS()
class NEONGAME_API ANeonAIResidueBase : public AActor
{
	GENERATED_BODY()
public:
	//Function
	ANeonAIResidueBase();
	virtual void BeginPlay() override;
	UFUNCTION(BlueprintCallable)
	bool IsValidOverlap( AActor* OtherActor,const FEffectWithPolicy& CurentEffectPolicy) const;
	UFUNCTION(Server, Reliable)
    void ServerExecuteDamage(AActor* TargetActor, const FEffectWithPolicy&EffectWithPolicy);
	//处理没配置GE动态处理
	UFUNCTION(Server, Reliable)
	void SimpleExecuteDamage(AActor* TargetActor);
	UFUNCTION(BlueprintCallable)
	void OnOverlap(AActor* TargetActor);
	UFUNCTION(BlueprintCallable)
	void OnEndOverlap(AActor* TargetActor);


protected:
	//Property
	//动态生成的GEHandle
	FActiveGameplayEffectHandle ActiveGameplayEffectHandle;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Config")
	EEffectActorType EffectActorType=EEffectActorType::Residue;
	//处理伤害的参数
	UPROPERTY(BlueprintReadWrite)
	FDamageEffectParams DamageEffectParams;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Config")
	FAIResidueData ResidueData;
	UPROPERTY(EditAnywhere,Category="Config")
	TArray<FEffectWithPolicy> EffectWithPolicys;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float ActorLevel{ 1.f };//GE应用的等级
};


