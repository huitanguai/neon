// 攻击碰撞控制相关动画事件  [liuxinghun]

#pragma once

#include "CoreMinimal.h"
#include "AnimNotifies/AnimNotify_PlayMontageNotify.h"
#include "GameplayTagContainer.h"
#include "NeonAttackCollisionNotify.generated.h"

/**
 *  Attack Collision Notify
 */
UCLASS(meta = (DisplayName = "AnimNotify_NeonAIMelee"))
class NEONGAME_API UNeonAttackCollisionNotify : public UAnimNotify_PlayMontageNotifyWindow
{
	GENERATED_BODY()
	
public:
	/* constructor */
	UNeonAttackCollisionNotify();

	/* overriden functions */
	virtual void NotifyBegin(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, float TotalDuration) override;
	virtual void NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation) override;
	FString GetNotifyName_Implementation() const override;

	//collision sockets should be passed when activating collision
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	TArray<FName> AttackCollisionSockets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	FGameplayTag AttackGameplayTag;
};
