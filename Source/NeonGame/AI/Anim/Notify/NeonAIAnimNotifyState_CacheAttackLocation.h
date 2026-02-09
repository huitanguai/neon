#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NeonAIAnimNotifyState_CacheAttackLocation.generated.h"

UCLASS()
class UNeonAIAnimNotifyState_CacheAttackLocation : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	static void CachedAttackLocation(USkeletalMeshComponent* MeshComp);

	static void ClearCachedAttackLocation(USkeletalMeshComponent* MeshComp);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bCachedAttackLocationEveryTick : 1 = false;
};
