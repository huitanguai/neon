#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Misc/EngineVersionComparison.h"

#include "Base/Components/NeonMeleeTraceCommon.h"

#include "AnimNotifyState_DropActorFromAnim.generated.h"

UCLASS(Meta = (DisplayName = "DropActorFromAnim"))
class UAnimNotifyState_DropActorFromAnim : public UAnimNotifyState
{
	GENERATED_BODY()

public:

	UAnimNotifyState_DropActorFromAnim();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> SpawnedActorClass = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UStaticMesh> SpawnedStaticMesh = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpawnedActorLifeTime = 10.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName AttachSocketName = NAME_None;
	
	FVector LastSocketLocation = FVector::ZeroVector;
	FRotator LastSocketRotator = FRotator::ZeroRotator;
	float LastDeltaTime = 0.f;

	FVector PrevSocketLocation = FVector::ZeroVector;
	FRotator PrevSocketRotator = FRotator::ZeroRotator;
	float PrevDeltaTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float VelocityRate =1;

	//一般不修改该值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FTransform FixedOffSetTransform = FTransform::Identity;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;	
};
