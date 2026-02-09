// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "AkAudioEvent.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "ProjectileFragment_AOEBuff.generated.h"

USTRUCT()
struct FAOERuntimeData
{
	GENERATED_BODY()
	
	FTimerHandle TickHandle;
	FTimerHandle EndHandle;
	float Elapsed = 0.f;
	// ... 其它运行时数据
};

class UNeonBuffBase;
class UCurveFloat;
class UAkAudioEvent;
/**
 * 生成一块区域Actor，会定时给进入的玩家上不同的buff或者伤害
 * AddBuff会在角色类里同步
 * 进入区域没有生成点，所以FBuffContext 里的HitResult不需要
 */
UCLASS()
class NEONGAME_API UProjectileFragment_AOEBuff : public UProjectileFragment
{
	GENERATED_BODY()
	
public:
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation,
	                                  EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
	
	// 没有buff就用这个
	// UPROPERTY(EditDefaultsOnly, Category="Area")
	// float DamagePerSecond = 5.f;
	// Actor class to spawn for the AOE; defaults to buff implementation.
	UPROPERTY(EditDefaultsOnly, Category="Area")
	TSubclassOf<class ANeonAOEActorBase> AOEActorClass;
	
	UPROPERTY(EditDefaultsOnly, Category="Area")
	float TickInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, Category="Area")
	float AreaDuration = 6.f;

	UPROPERTY(EditDefaultsOnly, Category="Area")
	float AreaRadius = 300.f;

	UPROPERTY(EditDefaultsOnly, Category="Area")
	FLinearColor AreaColor = FLinearColor::Green;

	UPROPERTY(EditDefaultsOnly, Category="Area|Fade")
	float FadeTime = 2.f;

	UPROPERTY(EditDefaultsOnly, Category="Area|Fade")
	TSoftObjectPtr<UCurveFloat> FadeCurve;

	UPROPERTY(EditDefaultsOnly, Category="Area|Fade")
	float FadeTick = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Area|Sound")
	TSoftObjectPtr<UAkAudioEvent> GasSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Area|Sound")
	TSoftObjectPtr<UAkAudioEvent> GasSoundEnd;

	UPROPERTY(EditDefaultsOnly, Category="AOE")
	TObjectPtr<UNiagaraSystem> NiagaraEffect;


	UPROPERTY(EditDefaultsOnly, Category="AOE|Indicator")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category="Area")
	bool bShowDebug = false;

	UPROPERTY(EditDefaultsOnly, Category="Area")
	bool bIsServerOnly = false;
};
