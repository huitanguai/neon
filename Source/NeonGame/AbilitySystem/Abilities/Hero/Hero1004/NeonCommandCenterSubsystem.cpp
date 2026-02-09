#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenterSubsystem.h"

#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenter.h" 
#include "Base/Character/NeonCharacterBase.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "LyraLogChannels.h"
#include "NeonGame/Buff/NeonBuffManagerSubsystem.h"

namespace CommandCenter
{
static FName OwningPlayerStateName(TEXT("OwningPlayerState"));
static FName BuffConfigName(TEXT("BuffConfig"));
static FName RepStateName(TEXT("CCState"));
static FName RepStateFieldName(TEXT("State"));
static FName RepStateGroundedName(TEXT("CCGrounded"));
}

UNeonCommandCenterSubsystem& UNeonCommandCenterSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	check(World);
	UNeonCommandCenterSubsystem* CC = UGameInstance::GetSubsystem<UNeonCommandCenterSubsystem>(World->GetGameInstance());
	check(CC);
	return *CC;
}

void UNeonCommandCenterSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetState();
}

void UNeonCommandCenterSubsystem::Deinitialize()
{
	ResetState();
	Super::Deinitialize();
}

void UNeonCommandCenterSubsystem::ResetState()
{
	PlayerCCMap.Empty();
	PlayerStateCCMap.Empty();
	CurrentCCStacks.Empty();
}

ANeonCommandCenter* UNeonCommandCenterSubsystem::SpawnCommandCenter(APlayerState* PlayerState, TSubclassOf<ANeonCommandCenter> CommandCenterClass) const
{
	if (!IsValid(PlayerState) || !CommandCenterClass)
	{
		return nullptr;
	}

	UWorld* World = PlayerState->GetWorld();
	if (!IsValid(World) || World->GetNetMode() == ENetMode::NM_Client)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = PlayerState->GetOwner();
	ANeonCommandCenter* CommandCenter = World->SpawnActor<ANeonCommandCenter>(CommandCenterClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (IsValid(CommandCenter))
	{
		SetOwningPlayerState(CommandCenter, PlayerState);
	}
	return CommandCenter;
}

ANeonCommandCenter* UNeonCommandCenterSubsystem::AcquireCommandCenter(APlayerState* PlayerState, const TSubclassOf<ANeonCommandCenter> CommandCenterClass)
{
	if (!IsValid(PlayerState))
	{
		return nullptr;
	}

	const TWeakObjectPtr<APlayerState> PlayerStateKey(PlayerState);
	if (TWeakObjectPtr<ANeonCommandCenter>* Existing = PlayerStateCCMap.Find(PlayerStateKey))
	{
		if (Existing->IsValid())
		{
			// Ensure owner is set on reuse
			SetOwningPlayerState(Existing->Get(), PlayerState);
			return Existing->Get();
		}

		PlayerStateCCMap.Remove(PlayerStateKey);
	}

	ANeonCommandCenter* CommandCenter = SpawnCommandCenter(PlayerState, CommandCenterClass);
	if (IsValid(CommandCenter))
	{
		const TWeakObjectPtr<ANeonCommandCenter> WeakCommandCenter(CommandCenter);
		CurrentCCStacks.Add(WeakCommandCenter, 0);
		PlayerStateCCMap.Add(PlayerStateKey, WeakCommandCenter);
	}
	return CommandCenter;
}

ANeonCommandCenter* UNeonCommandCenterSubsystem::GetActiveCommandCenter(AActor* Actor)
{
	if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Actor))
	{
		return GetActiveCommandCenterFromPlayerState(Character->GetPlayerState());
	}
	return nullptr;
}

ANeonCommandCenter* UNeonCommandCenterSubsystem::GetActiveCommandCenterFromPlayerState(APlayerState* PlayerState)
{
	if (!IsValid(PlayerState))
	{
		return nullptr;
	}

	const TWeakObjectPtr<APlayerState> PlayerStateKey(PlayerState);
	if (TWeakObjectPtr<ANeonCommandCenter>* Existing = PlayerStateCCMap.Find(PlayerStateKey))
	{
		ANeonCommandCenter* CommandCenter = Existing->Get();
		if (IsValid(CommandCenter))
		{
			if (IsCommandCenterActive(CommandCenter))
			{
				return CommandCenter;
			}
		}
		else
		{
			PlayerStateCCMap.Remove(PlayerStateKey);
		}
	}
	return nullptr;
}

TArray<ANeonCommandCenter*> UNeonCommandCenterSubsystem::GetAllActiveCommandCenters() const
{
	TArray<ANeonCommandCenter*> Result;
	for (const TPair<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<ANeonCommandCenter>>& Pair : PlayerStateCCMap)
	{
		if (!Pair.Key.IsValid() || !Pair.Value.IsValid())
		{
			continue;
		}

		ANeonCommandCenter* CommandCenter = Pair.Value.Get();
		if (IsCommandCenterActive(CommandCenter))
		{
			Result.Add(CommandCenter);
		}
	}
	return Result;
}

void UNeonCommandCenterSubsystem::NotifyCommandCenterActive(ANeonCommandCenter* CommandCenter, const bool bIsActive)
{
	if (!IsValid(CommandCenter))
	{
		return;
	}

	if (!bIsActive)
	{
		// 清理 Subsystem 内部数据
		UpdateCCStackValue(CommandCenter, 0);
	}

	OnCommandCenterActive.Broadcast(CommandCenter, bIsActive);
}

void UNeonCommandCenterSubsystem::UpdatePlayerCCRelation(ANeonCommandCenter* CommandCenter, AActor* Player, const bool bAddRelation)
{
	if (!IsValid(CommandCenter) || !IsValid(Player))
	{
		return;
	}

	const TWeakObjectPtr<AActor> PlayerKey(Player);
	TSet<TWeakObjectPtr<ANeonCommandCenter>>& CCSet = PlayerCCMap.FindOrAdd(PlayerKey);
	const TWeakObjectPtr<ANeonCommandCenter> WeakCommandCenter(CommandCenter);

	bool bRelationChanged = false;
	if (bAddRelation)
	{
		if (!CCSet.Contains(WeakCommandCenter))
		{
			CCSet.Add(WeakCommandCenter);
			bRelationChanged = true;
		}
	}
	else
	{
		bRelationChanged = CCSet.Contains(WeakCommandCenter);
		// 移除玩家<->CC关系
		CCSet.Remove(WeakCommandCenter);
		if (CCSet.Num() == 0)
		{
			PlayerCCMap.Remove(PlayerKey);
		}
	}

	// 每次关系变化，都检测最高 Stack 是否变化
	if (bRelationChanged)
	{
		CheckAndApplyPlayerBuff(Player, CommandCenter);
	}
}

void UNeonCommandCenterSubsystem::UpdateCCStackValue(ANeonCommandCenter* CommandCenter, const int32 NewStacks)
{
	if (!IsValid(CommandCenter))
	{
		return;
	}

	const TWeakObjectPtr<ANeonCommandCenter> WeakCommandCenter(CommandCenter);
	if (NewStacks <= 0)
	{
		CurrentCCStacks.Remove(WeakCommandCenter);
		for (TPair<TWeakObjectPtr<AActor>, TSet<TWeakObjectPtr<ANeonCommandCenter>>>& Pair : PlayerCCMap)
		{
			Pair.Value.Remove(WeakCommandCenter);
		}
	}
	else
	{
		CurrentCCStacks.FindOrAdd(WeakCommandCenter) = NewStacks;
	}

	for (const TPair<TWeakObjectPtr<AActor>, TSet<TWeakObjectPtr<ANeonCommandCenter>>>& Pair : PlayerCCMap)
	{
		AActor* Player = Pair.Key.Get();
		if (IsValid(Player))
		{
			CheckAndApplyPlayerBuff(Player, CommandCenter);
		}
	}
}

void UNeonCommandCenterSubsystem::RegisterClientCommandCenter(APlayerState* PlayerState, ANeonCommandCenter* CommandCenter)
{
	if (!IsValid(PlayerState) || !IsValid(CommandCenter))
	{
		return;
	}

	UWorld* World = PlayerState->GetWorld();
	if (!IsValid(World) || World->GetNetMode() != ENetMode::NM_Client)
	{
		return;
	}

	const TWeakObjectPtr<APlayerState> PlayerStateKey(PlayerState);
	PlayerStateCCMap.FindOrAdd(PlayerStateKey) = CommandCenter;
}

void UNeonCommandCenterSubsystem::UnregisterClientCommandCenter(ANeonCommandCenter* CommandCenter)
{
	if (!IsValid(CommandCenter))
	{
		return;
	}

	for (auto It = PlayerStateCCMap.CreateIterator(); It; ++It)
	{
		const bool bInvalidKey = !It.Key().IsValid();
		const bool bInvalidValue = !It.Value().IsValid();
		const bool bMatch = It.Value().Get() == CommandCenter;
		if (bInvalidKey || bInvalidValue || bMatch)
		{
			It.RemoveCurrent();
		}
	}
}

ANeonCommandCenter* UNeonCommandCenterSubsystem::GetHighestStackCC(AActor* Player, int32& OutMaxStack) const
{
	OutMaxStack = 0;
	ANeonCommandCenter* MaxCC = nullptr;
	TWeakObjectPtr<AActor> PlayerKey(Player);
	if (const TSet<TWeakObjectPtr<ANeonCommandCenter>>* CCSet = PlayerCCMap.Find(PlayerKey))
	{
		for (const TWeakObjectPtr<ANeonCommandCenter>& CC : *CCSet)
		{
			if (!CC.IsValid())
			{
				continue;
			}

			if (const int32* Stack = CurrentCCStacks.Find(CC))
			{
				if (*Stack > OutMaxStack)
				{
					OutMaxStack = *Stack;
					MaxCC = CC.Get();
				}
			}
		}
	}
	return MaxCC;
}

void UNeonCommandCenterSubsystem::CheckAndApplyPlayerBuff(AActor* Player, ANeonCommandCenter* CommandCenter)
{
	if (!IsValid(Player) || !IsValid(CommandCenter))
	{
		return;
	}

	UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(CommandCenter);
	if (!BuffManager)
	{
		return;
	}

	float CurrentStack = BuffManager->GetBuffStacks(Player, ENeonBuffType::CommandCenter);
	int32 MaxStack = 0;
	GetHighestStackCC(Player, MaxStack);
	if (MaxStack == CurrentStack)
	{
		return;
	}

	FBuffContext BuffContext;
	BuffManager->RemoveBuff(Player, ENeonBuffType::CommandCenter, BuffContext);
	if (MaxStack <= 0)
	{
		return;
	}

	FBuffConfig BuffConfig = GetBuffConfigFromCommandCenter(CommandCenter);
	BuffConfig.StacksPerAdd = MaxStack;
	BuffManager->AddBuff(Player, BuffConfig, BuffContext, CommandCenter);
}

bool UNeonCommandCenterSubsystem::IsCommandCenterActive(const ANeonCommandCenter* CommandCenter) const
{
	if (!IsValid(CommandCenter))
	{
		return false;
	}

	return CommandCenter->IsCommandCenterActive();
}

FBuffConfig UNeonCommandCenterSubsystem::GetBuffConfigFromCommandCenter(const ANeonCommandCenter* CommandCenter) const
{
	FBuffConfig Config;
	if (!IsValid(CommandCenter))
	{
		return Config;
	}

	if (const FStructProperty* BuffProp = FindFProperty<FStructProperty>(CommandCenter->GetClass(), CommandCenter::BuffConfigName))
	{
		const void* PropPtr = BuffProp->ContainerPtrToValuePtr<void>(CommandCenter);
		Config = *static_cast<const FBuffConfig*>(PropPtr);
	}
	else
	{
		UE_LOG(LogLyra, Warning, TEXT("CommandCenter missing BuffConfig property: %s"), *CommandCenter->GetName());
	}

	return Config;
}

APlayerState* UNeonCommandCenterSubsystem::GetOwningPlayerState(const ANeonCommandCenter* CommandCenter) const
{
	if (!IsValid(CommandCenter))
	{
		return nullptr;
	}

	if (const FObjectProperty* PSProp = FindFProperty<FObjectProperty>(CommandCenter->GetClass(), CommandCenter::OwningPlayerStateName))
	{
		return Cast<APlayerState>(PSProp->GetObjectPropertyValue_InContainer(CommandCenter));
	}

	return nullptr;
}

void UNeonCommandCenterSubsystem::SetOwningPlayerState(ANeonCommandCenter* CommandCenter, APlayerState* PlayerState) const
{
	if (!IsValid(CommandCenter))
	{
		return;
	}

	if (const FObjectProperty* PSProp = FindFProperty<FObjectProperty>(CommandCenter->GetClass(), CommandCenter::OwningPlayerStateName))
	{
		PSProp->SetObjectPropertyValue_InContainer(CommandCenter, PlayerState);
	}
}
