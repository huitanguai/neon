// Fill out your copyright notice in the Description page of Project Settings.


#include "GameAudioSubsystem.h"

#include "AkAuxBus.h"
#include "AkComponent.h"
#include "AkStateValue.h"
#include "AkSwitchValue.h"
#include "AkTrigger.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Player/LyraPlayerState.h"
#include "UObject/ConstructorHelpers.h"
#include "Tools/NeonLogSetting.h"

#if !WITH_SERVER_CODE || WITH_EDITOR
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#endif

UGameAudioSubsystem::UGameAudioSubsystem()
	: Super()
{
	static ConstructorHelpers::FObjectFinder<UDataTable> LayerConfigRef(TEXT("/Game/WwiseAudio/DataTable/DT_AkAudioEvent"));
	AkAudioEvents = LayerConfigRef.Object;
	//checkfSlow(AkAudioEvents);
}

int32 UGameAudioSubsystem::PostEvent(int32 EventId, class AActor* Actor)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (const FAkAudioEventInfo* const AkAudioEventInfo = GetAkAudioEventInfo(EventId))
	{
		if (Actor != nullptr)
		{
			const auto* AudioDevice = FAkAudioDevice::Get();
			if (UNLIKELY(!AudioDevice))
			{
				NEON_UE_LOG(this, LogNeonAudio, Verbose, TEXT("Failed to post AkAudioEvent '%s' on actor without an Audio Device."), *AkAudioEventInfo->AkEventPath.ToString());
				return AK_INVALID_PLAYING_ID;
			}

			if (UNLIKELY(!AudioDevice->IsInitialized()))
			{
				NEON_UE_LOG(this, LogNeonAudio, Verbose, TEXT("Failed to post AkAudioEvent '%s' with the Sound Engine uninitialized."), *AkAudioEventInfo->AkEventPath.ToString());
				return AK_INVALID_PLAYING_ID;
			}

			if (UNLIKELY(Actor->IsActorBeingDestroyed() || !IsValid(Actor)))
			{
				NEON_UE_LOG(this, LogNeonAudio, Error, TEXT("Failed to post AkAudioEvent '%s' with an actor that's not valid."), *AkAudioEventInfo->AkEventPath.ToString());
				return AK_INVALID_PLAYING_ID;
			}

			const auto* World = Actor->GetWorld();
			if (UNLIKELY(!World))
			{
				NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("Failed to post AkAudioEvent '%s' with an actor '%s' world that's not valid."), *AkAudioEventInfo->AkEventPath.ToString(), *Actor->GetName());
				return AK_INVALID_PLAYING_ID;
			}

			if (UNLIKELY(!World->AllowAudioPlayback()))
			{
				NEON_UE_LOG(this, LogNeonAudio, Verbose, TEXT("Failed to post AkAudioEvent '%s' with an actor '%s' world '%s' that doesn't allow audio playback."), *AkAudioEventInfo->AkEventPath.ToString(), *Actor->GetName(), *World->GetName());
				return AK_INVALID_PLAYING_ID;
			}

			UAkComponent* Component = AudioDevice->GetAkComponent(Actor->GetRootComponent(), FName(), nullptr, EAttachLocation::KeepRelativeOffset);
			if (UNLIKELY(!Component))
			{
				NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("Failed to post AkAudioEvent '%s' with an actor that doesn't have an AkComponent on Root."), *AkAudioEventInfo->AkEventPath.ToString());
				return AK_INVALID_PLAYING_ID;
			}
		}
		else
		{
			// 播放环境音效
			if (UAkAudioEvent* AkEventObject = static_cast<UAkAudioEvent*>(LoadAkEvent(EventId)))
			{
				return AkEventObject->PostAmbient(nullptr, nullptr, nullptr, static_cast<AkCallbackType>(0), nullptr);	
			}
			else if (WITH_EDITOR && bPostEventDebug)
			{
				NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise PostEvent %d Failed!!!!!"), EventId);
			}
		}
		return AK_INVALID_PLAYING_ID;
	}
	// 发送错误的事件日后添加日志
	if (WITH_EDITOR && bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise PostEvent %d Failed!!!!!"), EventId);
	}
#endif
	return AK_INVALID_PLAYING_ID;
}

int32 UGameAudioSubsystem::PostEventAtLocation(int32 EventId, const FVector& Location, const FRotator& Orientation)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkAudioEvent* AkEventObject = static_cast<UAkAudioEvent*>(LoadAkEvent(EventId)))
	{
		FOnAkPostEventCallback PostEventCallback;
#if WITH_EDITOR
		PostEventCallback.BindUFunction(this, "OnPostEvent");
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise PostEventAtLocation %d --->> %s"), EventId, *AkEventObject->GetFullName());
		}
#endif
		return AkEventObject->PostAtLocation(Location, Orientation, GetWorld(), nullptr, nullptr, nullptr, static_cast<AkCallbackType>(0), nullptr);
	}
	// 发送错误的事件日后添加日志
	if (WITH_EDITOR && bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise PostEventAtLocation %d Failed!!!!!"), EventId);
	}
	return -1;
#else
	return -1;
#endif
}

bool UGameAudioSubsystem::BroadcastAudioEvent(int32 EventId, class AActor* Actor)
{
	// 根据Actor获取相应的PlayerState
	static auto GetPlayerState = [](AActor* const Actor) -> ALyraPlayerState* const {
		ALyraPlayerState* PlayerState = Cast<ALyraPlayerState>(Actor);
		if (PlayerState == nullptr)
		{
			if (APawn* const Pawn = Cast<APawn>(Actor))
			{
				PlayerState = Pawn->GetPlayerState<ALyraPlayerState>();
			}
			else if (APlayerController* const PlayerController = Cast<APlayerController>(Actor))
			{
				PlayerState = PlayerController->GetPlayerState<ALyraPlayerState>();
			}
		}
		return PlayerState;
	};

	// 获取接收者
	auto GetAudioReceives = [this](const EAudioReceiveType AudioReceiveType, ALyraPlayerState* const triggerPlayerState, const FAkAudioEventInfo* const AkAudioEventInfo = nullptr) -> TArray<ALyraPlayerState*> const {
		TArray<ALyraPlayerState*> PlayerStates;
		switch (AudioReceiveType)
		{
		case EAudioReceiveType::Owner:
			if (triggerPlayerState != nullptr){
				PlayerStates.Add(triggerPlayerState);
			}
			break;
		case EAudioReceiveType::Team:
			if (triggerPlayerState != nullptr) {
				const int32 TeamId = triggerPlayerState->GetTeamId();
				AGameStateBase* const GameStateBase = GetWorld()->GetGameState();
				for (auto& PS : GameStateBase->PlayerArray)
				{
					ALyraPlayerState* const PlayerState = Cast<ALyraPlayerState>(PS);
					if (PlayerState && PlayerState->GetTeamId() == TeamId)
					{
						PlayerStates.Add(PlayerState);
					}
				}
			}
			break;
		case EAudioReceiveType::All:
			for (auto& PS : GetWorld()->GetGameState()->PlayerArray)
			{
				PlayerStates.Add(Cast<ALyraPlayerState>(PS));
			}
			break;

		case EAudioReceiveType::RangeCondition:
			// 获取玩家周围的接收者
			if (APawn* const Pawn = triggerPlayerState ? triggerPlayerState->GetPawn() : nullptr) {
				const FVector actorLocation = Pawn->GetActorLocation();
				const float rangeDistance = AkAudioEventInfo->ReceiveRangeDistance * AkAudioEventInfo->ReceiveRangeDistance;
				AGameStateBase* const GameStateBase = GetWorld()->GetGameState();
				for (auto& PS : GameStateBase->PlayerArray)
				{
					ALyraPlayerState* const PlayerState = Cast<ALyraPlayerState>(PS);
					if (APawn* const receivePawn = PlayerState ? PlayerState->GetPawn() : nullptr)
					{
						const FVector Distance = receivePawn->GetActorLocation() - actorLocation;
						if (Distance.SizeSquared2D() < rangeDistance)
						{
							PlayerStates.Add(PlayerState);
						}
					}
				}
			}
			break;
		}
		return PlayerStates;
	};

	// 获取指定队伍中的随机成员
	auto GetRandomPlayerStates = [this](const int32 TeamId) -> TArray<ALyraPlayerState*> const {
		TArray<ALyraPlayerState*> PlayerStates;
		AGameStateBase* const GameStateBase = GetWorld()->GetGameState();
		for (auto& PS : GameStateBase->PlayerArray)
		{
			ALyraPlayerState* const PlayerState = Cast<ALyraPlayerState>(PS);
			if (PlayerState)
			{
				// 每个队伍一个随机玩家
				if (TeamId == FGenericTeamId::NoTeam)
				{
					const int32 PlayerTeamId = PlayerState->GetTeamId();
					ALyraPlayerState** const PlayerStatePtr = PlayerStates.FindByPredicate([PlayerTeamId](ALyraPlayerState* const PS) -> bool { return PlayerTeamId == PS->GetTeamId(); });
					if (PlayerStatePtr != nullptr)
					{
						if (FMath::RandBool() != false)
						{
							*PlayerStatePtr = PlayerState;
						}
					}
					else
					{
						PlayerStates.Add(PlayerState);
					}
				}
				else if (PlayerState->GetTeamId() == TeamId)
				{
					ALyraPlayerState** const PlayerStatePtr = PlayerStates.FindByPredicate([TeamId](ALyraPlayerState* const PS) -> bool { return TeamId == PS->GetTeamId(); });
					if (PlayerStatePtr != nullptr)
					{
						if (FMath::RandBool() != false)
						{
							*PlayerStatePtr = PlayerState;
						}
					}
					else
					{
						PlayerStates.Add(PlayerState);
					}
				}
			}
		}
		return PlayerStates;
	};

	// 根据事件Id获取相应的配置数据
	if (const FAkAudioEventInfo* const AkAudioEventInfo = GetAkAudioEventInfo(EventId))
	{
		switch (AkAudioEventInfo->AudioTriggerType)
		{
		case EAudioTriggerType::System:
		case EAudioTriggerType::Specific:
			{
				ALyraPlayerState* const trigerPlayerState = GetPlayerState(Actor);
				TArray<ALyraPlayerState*> PlayerStates = GetAudioReceives(AkAudioEventInfo->AudioReceiveType, trigerPlayerState);
				for (auto& receivePlayerState : PlayerStates)
				{
					receivePlayerState->ClientPlaySoundAudio(Actor, EventId);
				}
			}
			break;
		case EAudioTriggerType::RandOneEachTeam:
			{
				TArray<ALyraPlayerState*> allTrigerPlayerStates = GetRandomPlayerStates(FGenericTeamId::NoTeam);
				for (auto& trigerPlayerState : allTrigerPlayerStates)
				{
					TArray<ALyraPlayerState*> allPlayerStates = GetAudioReceives(AkAudioEventInfo->AudioReceiveType, trigerPlayerState);
					for (auto& receivePlayerState : allPlayerStates)
					{
						receivePlayerState->ClientPlaySoundAudio(trigerPlayerState, EventId);
					}
				}
			}
			break;
		case EAudioTriggerType::RandOneInTeammate:
			if (ALyraPlayerState* const PlayerState = GetPlayerState(Actor))
			{
				// 获取指定队伍中的随机成员
				TArray<ALyraPlayerState*> allTrigerPlayerStates = GetRandomPlayerStates(PlayerState->GetTeamId());
				if (allTrigerPlayerStates.Num() > 0)
				{
					ALyraPlayerState* const playerState = allTrigerPlayerStates[0];
					TArray<ALyraPlayerState*> allPlayerStates = GetAudioReceives(AkAudioEventInfo->AudioReceiveType, playerState);
					for (auto& receivePlayerState : allPlayerStates)
					{
						receivePlayerState->ClientPlaySoundAudio(playerState, EventId);
					}
				}
			}
			break;
		case EAudioTriggerType::RangeCondition:
			// 获取指定范围内的玩家
			if (Actor != nullptr)
			{
				auto GetAllRangePlayerStates = [this](class AActor* Actor, float RangeDistance) -> TArray<ALyraPlayerState*> const
				{
					TArray<ALyraPlayerState*> PlayerStates;
					AGameStateBase* const GameStateBase = GetWorld()->GetGameState();
					const FVector actorLocation = Actor->GetActorLocation();
					for (auto& PS : GameStateBase->PlayerArray)
					{
						ALyraPlayerState* const PlayerState = Cast<ALyraPlayerState>(PS);
						if (APawn* const Pawn = PlayerState ? PlayerState->GetPawn() : nullptr)
						{
							const FVector Distance = Pawn->GetActorLocation() - actorLocation;
							if (Distance.SizeSquared2D() < RangeDistance)
							{
								PlayerStates.Add(PlayerState);
							}
						}
					}
					return PlayerStates;
				};

				// 根据距离范围获取音效事件目标玩家可能会出现交叉重复,需要进行去重
				TArray<ALyraPlayerState*> allTrigerPlayerStates = GetAllRangePlayerStates(Actor, AkAudioEventInfo->TriggerRangeDistance * AkAudioEventInfo->TriggerRangeDistance);
				TArray<ALyraPlayerState*> allPlayerStates;
				for (auto& trigerPlayerState : allTrigerPlayerStates)
				{
					auto PlayerStates = GetAudioReceives(AkAudioEventInfo->AudioReceiveType, trigerPlayerState);
					for (auto& receivePlayerState : PlayerStates)
					{
						allPlayerStates.AddUnique(receivePlayerState);
					}
				}
				ALyraPlayerState* const trigerPlayerState = GetPlayerState(Actor);
				for (auto& playerState : allTrigerPlayerStates)
				{
					playerState->ClientPlaySoundAudio(trigerPlayerState, EventId);
				}
			}
			break;
		default:
			break;
		}

		return true;
	}

	return false;
}

void UGameAudioSubsystem::SetRTPCValue(const FString RTPCValue, float Value, int32 InterpolationTimeMs,class AActor* Actor)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkRtpc* AkRtpcObject = static_cast<UAkRtpc*>(LoadAkRtpc(RTPCValue)))
	{
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise SetRTPCValue %s"), *RTPCValue);
		}
		UAkGameplayStatics::SetRTPCValue(AkRtpcObject, Value, InterpolationTimeMs, Actor);
		return;
	}
	// 发送错误的事件日后添加日志
	if (bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise SetRTPCValue %s Failed!!!!!"), *RTPCValue);
	}
#endif
}

void UGameAudioSubsystem::ResetRTPCValue(const FString RTPCValue, int32 InterpolationTimeMs, class AActor* Actor)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkRtpc* AkRtpcObject = static_cast<UAkRtpc*>(LoadAkRtpc(RTPCValue)))
	{
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise ResetRTPCValue %s"), *RTPCValue);
		}
		UAkGameplayStatics::ResetRTPCValue(AkRtpcObject, InterpolationTimeMs, Actor);
		return;
	}
	// 发送错误的事件日后添加日志
	if (bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise ResetRTPCValue %s Failed!!!!!"), *RTPCValue);
	}
#endif
}

void UGameAudioSubsystem::SetState(const FString& StateValue)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkStateValue* const AkStateValue = static_cast<UAkStateValue*>(LoadAkStateValue(StateValue)))
	{
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise SetState %s"), *StateValue);
		}
		UAkGameplayStatics::SetState(AkStateValue);
		return;
	}
	// 发送错误的事件日后添加日志
	if (bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise SetState %s Failed!!!!!"), *StateValue);
	}
#endif
}

void UGameAudioSubsystem::PostTrigger(const FString& TriggerValue, class AActor* Actor)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkTrigger* const AkTrigger = static_cast<UAkTrigger*>(LoadAkTriggerValue(TriggerValue)))
	{
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise PostTrigger %s"), *TriggerValue);
		}
		UAkGameplayStatics::PostTrigger(AkTrigger,  Actor);
		return;
	}
	// 发送错误的事件日后添加日志
	if (bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise PostTrigger %s Failed!!!!!"), *TriggerValue);
	}
#endif
}

void UGameAudioSubsystem::SetSwitch(const FString& SwitchValue, class AActor* Actor)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (UAkSwitchValue* const AkSwitchValue = static_cast<UAkSwitchValue*>(LoadAkSwitchValue(SwitchValue)))
	{
		if (WITH_EDITOR && bPostEventDebug)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise SetSwitch %s"), *SwitchValue);
		}
		UAkGameplayStatics::SetSwitch(AkSwitchValue, Actor);
		return;
	}
	// 发送错误的事件日后添加日志
	if (bPostEventDebug)
	{
		NEON_UE_LOG(this, LogNeonAudio, Warning, TEXT("WWise SetSwitch %s Failed!!!!!"), *SwitchValue);
	}
#endif
}

void UGameAudioSubsystem::SetOutdoorsRoomParameters(const FString& AuxBusName, float ReverbLevel, float TransmissionLoss, float AuxSendLevel)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	FAkOutdoorsRoomParameters OutdoorsRoomParameters;
	OutdoorsRoomParameters.ReverbAuxBus = static_cast<UAkAuxBus*>(LoadAkAuxBus(AuxBusName));
	OutdoorsRoomParameters.ReverbLevel = ReverbLevel;
	OutdoorsRoomParameters.TransmissionLoss = TransmissionLoss;
	OutdoorsRoomParameters.AuxSendLevel = AuxSendLevel;
	UAkGameplayStatics::SetOutdoorsRoomParameters(OutdoorsRoomParameters);
#endif
}

void UGameAudioSubsystem::ResetOutdoorsRoomParams() const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	UAkGameplayStatics::ResetOutdoorsRoomParams();
#endif
}

void UGameAudioSubsystem::OnPostEvent(int CallbackType, UObject* CallbackInfo)
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	if (const UAkCallbackInfo* const AkCallbackInfo = Cast<UAkCallbackInfo>(CallbackInfo))
	{
		if (AkCallbackInfo->AkComponent != nullptr)
		{
			NEON_UE_LOG(this, LogNeonAudio, Log, TEXT("WWise OnPostEvent %d %s %s"), CallbackType, *(AkCallbackInfo->AkComponent.GetFullName()),
				*(AkCallbackInfo->AkComponent.Get()->GetOwner()->GetFullName()));	
		}
	}
#endif
}

UObject* UGameAudioSubsystem::LoadAkEvent(int32 EventId) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
#if WITH_EDITOR
	if (AkAudioEvents != nullptr)
#endif
	{
		for (TMap<FName, uint8*>::TConstIterator RowMapIter(AkAudioEvents->GetRowMap().CreateConstIterator()); RowMapIter; ++RowMapIter)
		{
			const FAkAudioEventInfo* const AkAudioEventInfo = reinterpret_cast<FAkAudioEventInfo*>(RowMapIter.Value());
			if (AkAudioEventInfo->EventId == EventId)
			{
				// 加载音频事件资源
				return AkAudioEventInfo->AkEventPath.LoadSynchronous();
			}
		}
	}
#endif
	return nullptr;
}

const FAkAudioEventInfo* UGameAudioSubsystem::GetAkAudioEventInfo(int32 EventId) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
#if WITH_EDITOR
	if (AkAudioEvents != nullptr)
#endif
	{
		for (TMap<FName, uint8*>::TConstIterator RowMapIter(AkAudioEvents->GetRowMap().CreateConstIterator()); RowMapIter; ++RowMapIter)
		{
			const FAkAudioEventInfo* const AkAudioEventInfo = reinterpret_cast<FAkAudioEventInfo*>(RowMapIter.Value());
			if (AkAudioEventInfo->EventId == EventId)
			{
				return AkAudioEventInfo;
			}
		}
	}
#endif
	return nullptr;
}

UObject* UGameAudioSubsystem::LoadAkRtpc(const FString& RTPCValue) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	// 加载音频事件资源
	return LoadObject<UAkRtpc>(nullptr, *(AkEventResourcePath + "/Events/AkRtpc/" + RTPCValue));
#else
	return nullptr;
#endif
}

UObject* UGameAudioSubsystem::LoadAkStateValue(const FString& StateValue) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	// 加载音频事件资源
	return LoadObject<UAkStateValue>(nullptr, *(AkEventResourcePath + "/Events/AkState/" + StateValue));
#else
	return nullptr;
#endif
}

UObject* UGameAudioSubsystem::LoadAkTriggerValue(const FString& TriggerValue) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	// 加载音频事件资源
	return LoadObject<UAkTrigger>(nullptr, *(AkEventResourcePath + "/Events/AkTrigger/" + TriggerValue));
#else
	return nullptr;
#endif
}

UObject* UGameAudioSubsystem::LoadAkSwitchValue(const FString& AkSwitchValue) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	// 加载音频事件资源
	return LoadObject<UAkSwitchValue>(nullptr, *(AkEventResourcePath + "/Events/AkSwitch/" + AkSwitchValue));
#else
	return nullptr;
#endif
}

UObject* UGameAudioSubsystem::LoadAkAuxBus(const FString& AkAuxBus) const
{
#if !WITH_SERVER_CODE || WITH_EDITOR
	// 加载音频事件资源
	return LoadObject<UAkAuxBus>(nullptr, *(AkEventResourcePath + "/Events/AkAuxBus/" + AkAuxBus));
#else
	return nullptr;
#endif
}
