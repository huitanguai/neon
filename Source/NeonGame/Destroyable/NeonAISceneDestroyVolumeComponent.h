// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Animation/AnimMontage.h"
#include "Containers/Queue.h"
#include "Engine/HitResult.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Character/NeonCharacterDefines.h"
#include "Runtime/Engine/Classes/Components/SphereComponent.h"
#include "Runtime/Engine/Classes/Components/PrimitiveComponent.h"
#include "Base/Hit/NeonDismemberPart.h"
//#include "Destroyable/SceneDestroyable.h"
#include "NeonAISceneDestroyVolumeComponent.generated.h"

class ANeonAICharacter;
class ASceneDestroyable;
// 收集AICharcter上的ShapeComponent, 命名固定前缀，
// 给这些Shape绑定overlap事件
// 收到overlap事件时，判断基类场景可破坏物
// 检查HitLevel
// 抛事件给owner，生成masterfield
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UNeonAISceneDestroyVolumeComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UNeonAISceneDestroyVolumeComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void OnRegister() override;
	virtual void OnUnregister() override;
public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	UPROPERTY()
	TArray< TObjectPtr< UShapeComponent >> ShapeCompList;

	void InitShapeCompList();

	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult);

	TSet<TObjectPtr< ASceneDestroyable>> ProcessingSceneDestroyable;

	// 破坏物等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SceneDestroyable", meta = (ClampMin = "0", UIMin = "0"))
	int32 SceneDestroyableLevel = 1;
		
	// 对破坏物造成的冲量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SceneDestroyable", meta = (ClampMin = "0"))
	float SceneDestroyableMagnitude = 0;

protected:
	UPROPERTY(Transient)
	TObjectPtr<ANeonAICharacter> OwnerCharacter;
};
