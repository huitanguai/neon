
// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonTrampleTraceComponent.generated.h"


class UNeonAIAbilityBumpBase;
class ACharacter;
class UGameplayAbility;
class UGameplayEffect;
class UCapsuleComponent;


USTRUCT(BlueprintType)
struct FCapsuleParams
{
	GENERATED_BODY()
	//胶囊体半径
	UPROPERTY(BlueprintReadWrite,EditInstanceOnly)
	float InRadius = 50.f;
	//胶囊体半高
	UPROPERTY(BlueprintReadWrite,EditInstanceOnly)
	float InHalfHeight = 100.f;
	//胶囊体旋转角度
	UPROPERTY(BlueprintReadWrite,EditInstanceOnly)
	FRotator InRotate = FRotator(0,0,0);
	//胶囊体位置偏移量
	UPROPERTY(BlueprintReadWrite,EditInstanceOnly)
	FVector InLocOffset = FVector(0,0,0);
};



//践踏伤害组件，巨型怪物移动时碰到体型小的的角色/怪物时
UCLASS(BlueprintType,ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonTrampleTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNeonTrampleTraceComponent();

protected:
	
	virtual void BeginPlay() override;

public:
	/* 伤害检测的骨骼名称数组 */
	UPROPERTY(EditDefaultsOnly,Category = "Trample Trace")
	TArray<FName> SockedNames;

	UPROPERTY(BlueprintReadWrite,Category="Trample Trace Capsule")
	FCapsuleParams CapsuleParams;
	
	UFUNCTION(BlueprintCallable)
	TArray<ACharacter*> GetAllControlledPlayer();


	UFUNCTION(BlueprintCallable)
	void SetTrampleInfo(float Damage,float Intensity,bool bRepel)
	{
		TrampleDamage = Damage;
		RepelIntensity = Intensity;
		bIsRepel = bRepel;
	}


	UFUNCTION(BlueprintCallable,NetMulticast, Reliable)
	void NetMulticast_StartTrampleEffect(ACharacter* Players,FName SockedName,UMeshComponent* MeshComponent);
	
	UFUNCTION(BlueprintCallable)
	void SetPlayerCameraShake(const TArray<ACharacter*>& Players,const TSubclassOf<UCameraShakeBase>& CameraShake,float DefaultDistance = 0.f);

	UFUNCTION(BlueprintCallable)
	void TrampleTrace_Start(const FName& BindSockedName,const bool& bIsVisiable = false);

	UFUNCTION(BlueprintCallable)
	void TrampleTrace_Stop(const FName& BindSockedName,const bool& bIsVisiable = false);


	
	
protected:


	//击退强度(数值为倍数关系，默认为1)
	UPROPERTY()
	float RepelIntensity = 1.f;

	//是否开启击退效果
	UPROPERTY()
	bool bIsRepel = false;

	// 践踏伤害 
	UPROPERTY()
	float TrampleDamage = 0.f;
	

	UPROPERTY()
	TMap<FName,TObjectPtr<UCapsuleComponent>> SockedToCapsuleMap;

	UFUNCTION()
	void OnCapsuleComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
										int32 OtherBodyIndex, bool bFromSweep, const FHitResult & SweepResult);
	
};
