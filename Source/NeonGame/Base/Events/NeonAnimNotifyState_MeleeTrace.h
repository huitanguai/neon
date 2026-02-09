#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Base/Components/NeonMeleeTraceCommon.h"
#include "NeonAnimNotifyState_MeleeTrace.generated.h"

UCLASS(DisplayName = "Neon Melee Trace")
class NEONGAME_API UNeonAnimNotifyState_MeleeTrace : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;	
		
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float FrameDeltaTime,
		const FAnimNotifyEventReference& EventReference) override;

	void ProcessingHitMissLogic(USkeletalMeshComponent* MeshComp, float FrameDeltaTime);

#if WITH_EDITOR
	void DrawDebugByPhysicsBody(USkeletalMeshComponent* MeshComp);
#endif
	
	UPROPERTY(EditInstanceOnly, Category = "Setup")
	FNeonMeleeTraceInfo MeleeTraceInfo;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditInstanceOnly, Category = "Debug")
	bool bShouldDrawDebugInEditor = false;

	UPROPERTY(EditInstanceOnly, Category = "Debug")
	float DebugDrawDuration = 1.0f;

	TArray<FVector> PreviousFrameSamples;
	TWeakObjectPtr<UMeshComponent> DebugMeshComponent = nullptr;

	// 物理胶囊体检测上一帧数据
	TMap<FName, TArray<FNeonPhysicsBodyState>> PreviousFramePhysicsBodyStates;
#endif

	struct FNotifyData
	{
		FNotifyData()
		{
			ActorUniqueID = 0;
			AnimNotifyStateUniqueID = 0;
			bMissHitActivates = false;
			PreviousTraceMidPoint = FVector::ZeroVector;
		}

		// 拥有Actor的唯一ID
		uint32 ActorUniqueID;
		// 拥有动画通知状态的唯一ID
		uint32 AnimNotifyStateUniqueID;
		// 未受击是否已经激活
		bool bMissHitActivates;
		// 上一帧检测的的中心点
		FVector PreviousTraceMidPoint;
		
		struct Predicate
		{
			uint32 ActorUniqueID;
			uint32 AnimNotifyStateUniqueID;
			Predicate(uint32 InActorUniqueID, uint32 InAnimNotifyStateUniqueID) : ActorUniqueID(InActorUniqueID),AnimNotifyStateUniqueID(InAnimNotifyStateUniqueID) {}

			bool operator()(const FNotifyData& NotifyData) const
			{
				return NotifyData.ActorUniqueID == ActorUniqueID && NotifyData.AnimNotifyStateUniqueID == AnimNotifyStateUniqueID;
			}
		};
	};

	// 动画通知的使用数据，已经保证了每次使用的数据唯一性
	TArray<FNotifyData> NotifyDatas;
};
