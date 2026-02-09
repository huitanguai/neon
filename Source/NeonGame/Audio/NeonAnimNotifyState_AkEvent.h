// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NeonAnimNotifyState_AkEvent.generated.h"

class UAkAudioEvent;

// 保存播放AK事件的ID
USTRUCT()
struct FNeonAnimNotifyState_SaveAkEventIDKey
{
	GENERATED_BODY()

	FNeonAnimNotifyState_SaveAkEventIDKey()
	{
		AkOwnerActorUniqID = 0;
		AkOwnerAnimNotifyStateUniqID = 0;
	}
	
	FNeonAnimNotifyState_SaveAkEventIDKey(uint32 InAkOwnerActorUniqID, uint32 InAkOwnerAnimNotifyStateUniqID)
		: AkOwnerActorUniqID(InAkOwnerActorUniqID), AkOwnerAnimNotifyStateUniqID(InAkOwnerAnimNotifyStateUniqID)
	{
	}
	
	// 播放AK事件的拥有Actor的唯一ID
	uint32 AkOwnerActorUniqID;
	// 播放AK事件的拥有动画通知状态的唯一ID
	uint32 AkOwnerAnimNotifyStateUniqID;

	friend uint32 GetTypeHash(const FNeonAnimNotifyState_SaveAkEventIDKey& IDKey)
	{
		return HashCombine(GetTypeHash(IDKey.AkOwnerActorUniqID), GetTypeHash(IDKey.AkOwnerAnimNotifyStateUniqID));
	}

	friend bool operator==(const FNeonAnimNotifyState_SaveAkEventIDKey& A, const FNeonAnimNotifyState_SaveAkEventIDKey& B)
	{
		return A.AkOwnerActorUniqID == B.AkOwnerActorUniqID && A.AkOwnerAnimNotifyStateUniqID == B.AkOwnerAnimNotifyStateUniqID;
	}
};

/**
 * 
 */
UCLASS(meta = (DisplayName = "Neon Ak Event"))
class NEONGAME_API UNeonAnimNotifyState_AkEvent : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UNeonAnimNotifyState_AkEvent();
	
	
	virtual void NotifyBegin(
		USkeletalMeshComponent * MeshComp,
		UAnimSequenceBase * Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;
	
	virtual void NotifyEnd(
		USkeletalMeshComponent * MeshComp,
		UAnimSequenceBase * Animation,
		const FAnimNotifyEventReference& EventReference) override;

protected:
	// 是否是使用角色上的AK组件
	UPROPERTY(EditAnywhere, Category = "Config")
	bool bFollow;

	// 如果没有AK组件创建AK组件附件到那个插槽上
	UPROPERTY(EditAnywhere, Category = "Config")
	FName AttachName;

	// 使用AK资产进行停止播放声音
	UPROPERTY(EditAnywhere, Category = "Config")
	bool bUseStopAkEvent;

	// 播放声音的AK资产
	UPROPERTY(EditAnywhere, Category = "Config")
	TObjectPtr<UAkAudioEvent> PlayAkEvent;

	// 停止播放声音的AK资产
	UPROPERTY(EditAnywhere, meta = (EditCondition = bUseStopAkEvent), Category = "Config")
	TObjectPtr<UAkAudioEvent> StopAkEvent;

	// 保存每个对象对应的AkEventID
	TMap<FNeonAnimNotifyState_SaveAkEventIDKey, int32> SaveAkEventIDs;
};
