// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/DataTable.h"
#include "AkAudioEvent.h"
#include "GameAudioSubsystem.generated.h"

class UAkAudioEvent;

// 音频事件发起触发类型条件
UENUM(BlueprintType)
enum class EAudioTriggerType : uint8
{
	System              UMETA(DisplayName = "系统触发"),
	Specific            UMETA(DisplayName = "指定玩家触发"),
	RandOneEachTeam     UMETA(DisplayName = "每队随机一个玩家触发"),
	RandOneInTeammate   UMETA(DisplayName = "玩家队伍随机一个成员触发"),
	RangeCondition      UMETA(DisplayName = "距离范围条件触发"),
};

// 音频事件接收者类型
UENUM(BlueprintType)
enum class EAudioReceiveType : uint8
{
	Owner               UMETA(DisplayName = "仅触发者接收"),
	Team                UMETA(DisplayName = "触发者自己及小队接收"),
	All                 UMETA(DisplayName = "所有局内玩家接收"),
	RangeCondition      UMETA(DisplayName = "距离范围条件接收"),
};

// 自定义结构体用于限制AkAudioEvent资源的选择路径
USTRUCT(BlueprintType)
struct FRestrictedAkEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	TSoftObjectPtr<UAkAudioEvent> AkEvent;

	FString ToString() const
	{
		return AkEvent.ToString();
	}

	UAkAudioEvent* LoadSynchronous() const
	{
		return AkEvent.LoadSynchronous();
	}

	operator bool() const
	{
		return !AkEvent.IsNull();
	}

	UAkAudioEvent* operator->() const
	{
		return AkEvent.Get();
	}
};

// 音频事件资源定义,根据事件ID触发相应的音效事件
USTRUCT(BlueprintType)
struct NEONGAME_API FAkAudioEventInfo : public FTableRowBase
{
	GENERATED_BODY()

	// 事件ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	int32 EventId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	double EventCD = -1.0;

	// 事件优先级,值越大优先级越高
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	int32 Priority = -1;

	// 音频事件资源，只允许选择部分文件夹下的VO
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	FRestrictedAkEvent AkEventPath;

	// 事件触发类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	EAudioTriggerType AudioTriggerType = EAudioTriggerType::System;

	// 触发距离条件
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic", meta = (EditCondition = "AudioTriggerType==EAudioTriggerType::RangeCondition"))
	float TriggerRangeDistance = .0f;

	// 事件接收类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic")
	EAudioReceiveType AudioReceiveType = EAudioReceiveType::Owner;

	// 接收距离条件
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audiokinetic", meta = (EditCondition = "AudioReceiveType==EAudioReceiveType::RangeCondition"))
	float ReceiveRangeDistance = .0f;
};

/**
 * WWise音效功能接口,服务器自动屏蔽相应的功能
 */
UCLASS(config = game)
class NEONGAME_API UGameAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	UGameAudioSubsystem();

protected:
	// 音频事件资源路径
	UPROPERTY(EditDefaultsOnly, config, Category = Settings)
	FString AkEventResourcePath = "/Game/WwiseAudio/";

	// 是否打印PostEvent信息
	UPROPERTY(EditDefaultsOnly, config, Category = Settings)
	uint8 bPostEventDebug : 1 = false;

	// 音频事件资源
	UPROPERTY(Transient, BlueprintReadOnly, Category = Settings)
	TObjectPtr<UDataTable> AkAudioEvents;

public:
	// 3D声音必须指定Actor，否则为环境音效
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic|Actor", meta = (AdvancedDisplay = "1"))
	int32 PostEvent(int32 EventId, class AActor* Actor = nullptr);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic", meta = (AdvancedDisplay = "2"))
	int32 PostEventAtLocation(int32 EventId, const FVector& Location, const FRotator& Orientation);

	// 广播音效
	UFUNCTION(BlueprintCallable, Category = "Audiokinetic|Actor", meta = (AdvancedDisplay = "3"))
	bool BroadcastAudioEvent(int32 EventId, class AActor* Actor = nullptr);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic", meta = (AdvancedDisplay = "7"))
	void SetRTPCValue(const FString RTPCValue, float Value, int32 InterpolationTimeMs, class AActor* Actor);

	//UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic", meta = (AdvancedDisplay = "8"))
	//void GetRTPCValue(const FString RTPCValue, int32 PlayingID, ERTPCValueType InputValueType, float& Value, ERTPCValueType& OutputValueType, class AActor* Actor);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic", meta = (AdvancedDisplay = "9"))
	void ResetRTPCValue(const FString RTPCValue, int32 InterpolationTimeMs, class AActor* Actor);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic", meta = (AdvancedDisplay = "10"))
	void SetState(const FString& StateValue);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic|Actor", meta = (AdvancedDisplay = "11"))
	void PostTrigger(const FString& TriggerValue, class AActor* Actor);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic|Actor", meta = (AdvancedDisplay = "12"))
	void SetSwitch(const FString& SwitchValue, class AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Audiokinetic|Spatial Audio")
	void SetOutdoorsRoomParameters(const FString& AuxBusName, float ReverbLevel = 1.0f, float TransmissionLoss = 0.0f, float AuxSendLevel = 0.0f);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic|Spatial Audio")
	void ResetOutdoorsRoomParams() const;

protected:
	UFUNCTION()
	void OnPostEvent(int CallbackType, UObject* CallbackInfo);

	// 根据事件名称加载音频事件资源
	UObject* LoadAkEvent(int32 EventId) const;

	const FAkAudioEventInfo* GetAkAudioEventInfo(int32 EventId) const;

	// 根据RTPC名称加载
	UObject* LoadAkRtpc(const FString& RTPCValue) const;

	UObject* LoadAkStateValue(const FString& StateValue) const;

	UObject* LoadAkTriggerValue(const FString& TriggerValue) const;

	UObject* LoadAkSwitchValue(const FString& AkSwitchValue) const;

	UObject* LoadAkAuxBus(const FString& AkAuxBus) const;

};
