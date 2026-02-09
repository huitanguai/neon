// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NiagaraActor.h"
#include "Task/LocationActorBase.h"
#include "Delegates/DelegateCombinations.h"
#include "Character/NeonCharacterDefines.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Runtime/Experimental/FieldSystem/Source/FieldSystemEngine/Public/Field/FieldSystemActor.h"
#include "Runtime/Experimental/GeometryCollectionEngine/Public/GeometryCollection/GeometryCollectionComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "SceneDestroyable.generated.h"

class USphereComponent;
class UNiagaraSystem;


UENUM()
enum EDestroyableState
{
	// 处于可被破坏状态
	DestroyableState_Active,
	// 正在破碎过程中，MasterField 已生成
	DestroyableState_Exploding,
	// 破碎完了，碎片也隐藏，这个时候可以择机销毁
	DestroyableState_Destroy
};

UCLASS()
class NEONGAME_API ASceneDestroyable : public AActor, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:	
	ASceneDestroyable();

	//~AActor interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~End of AActor interface

	//~INeonDamageHandlerInterface interface
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
	//~End of INeonDamageHandlerInterface interface

protected:
	bool ExtractSceneDamage(const FNeonDamageContext& Ctx, float& OutDamage, int32& OutLevel) const;

	// ---------------------------------------------------------------------
	//  Destruction Flow
	// ---------------------------------------------------------------------
	void SetDestroyableState(EDestroyableState NewState);
	void HandleDestruction(const FVector& Direction, float Impulse);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_SetExplosionEnabled(bool bEnabled);

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnGenerateMasterField(FVector Location, FRotator Rotation, float Magnitude, float Scale);

	void GenerateMasterField(FVector Location, FRotator Rotation, float Magnitude, float Scale);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayEffect(FVector Direction, float Impulse);

	UFUNCTION(BlueprintImplementableEvent)
	void OnServerDestroyed();

	UFUNCTION()
	void OnChaosBreakEvent(const FChaosBreakEvent& BreakEvent);

	// ---------------------------------------------------------------------
	//  Delete Timer
	// ---------------------------------------------------------------------
	void BeginDeleteHandler();
	void DeleteSelf();

public:
    // ---------------------------------------------------------------------
    //  Interaction (e.g., AI overlap)
    // ---------------------------------------------------------------------
    void OnBeginOverlap(ANeonAICharacter* OverlappedAICharacter, float SceneDestroyableMagnitude);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destroyable")
	TObjectPtr<UStaticMeshComponent> StaticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destroyable")
	TObjectPtr<USceneComponent> NiagaraAttachPoint;
	
    // ---------------------------------------------------------------------
    //  Editable Settings
    // ---------------------------------------------------------------------

	// 最大生命
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0"))
    float MaxHP = 100.f;

	// Niagara 飞行的强度 倍率 乘上武器冲量
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0"))
    float NiagaraStrengthMultiplier = 1.f;

	// Niagara 散射的锥形角度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0"))
	float NiagaraConeAngle = 80.f;

	// Niagara 碎片大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0"))
	float NiagaraScale = 1.f;

	// 当前破坏等级，高于此等级才能破坏
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0"))
    int32 SceneDestroyableLevel = 1;

	// 向物体外表面方向的权重（沿着外法线方向炸开）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0", ClampMax = "1"))
	float NormalWeight = 0.f;

	// 向物体中心方向的权重（向着物体内部趋势）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0", ClampMax = "1"))
	float CenterWeight = 1.f;

	// 消失的时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
    float TimeToDelete = 10.f;

	// 暂时没用，是怪物技能破坏使用的
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
    float OverlapTimeStep = 0.5f;

	// 播放的特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable|Lifetime")
	TObjectPtr<UNiagaraSystem> DestructionEffect;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable|Lifetime")
	float NiagaraLifeTime = 4.f;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable|Lifetime")
	float NiagaraDelayReleaseTime = 1.f;

    // ---------------------------------------------------------------------
    //  Runtime State server only
    // ---------------------------------------------------------------------
    UPROPERTY()
    float CurHP = 0.f;

    UPROPERTY()
    TEnumAsByte<EDestroyableState> CurDestroyableState = EDestroyableState::DestroyableState_Active;

    FTimerHandle DeleteSelfTimerHandle;
    float LastOverLapTime = 0.f;

public:
	FORCEINLINE int32 GetSceneDestroyableLevel() const { return SceneDestroyableLevel; }
};

