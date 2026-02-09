// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraWorldSettings.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "Misc/UObjectToken.h"
#include "Logging/MessageLog.h"
#include "LyraLogChannels.h"
#include "Engine/AssetManager.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbility_TriggerInvasion.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraWorldSettings)

#if WITH_EDITOR
#include "Editor.h"
#endif

ALyraWorldSettings::ALyraWorldSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FPrimaryAssetId ALyraWorldSettings::GetDefaultGameplayExperience() const
{
	FPrimaryAssetId Result;
	if (!DefaultGameplayExperience.IsNull())
	{
		Result = UAssetManager::Get().GetPrimaryAssetIdForPath(DefaultGameplayExperience.ToSoftObjectPath());

		if (!Result.IsValid())
		{
			NEON_UE_LOG(this, LogLyraExperience, Error, TEXT("%s.DefaultGameplayExperience is %s but that failed to resolve into an asset ID (you might need to add a path to the Asset Rules in your game feature plugin or project settings"),
				*GetPathNameSafe(this), *DefaultGameplayExperience.ToString());
		}
	}
	return Result;
}

int32 ALyraWorldSettings::GetModeMapDifficultID()
{
	return ModeMapDifficultID;
}

void ALyraWorldSettings::SetModeMapDifficultID(int32 NewID)
{
	ModeMapDifficultID = NewID;
	Modify();
	OnModeMapDifficultChangeDelegate.Broadcast(ModeMapDifficultID);
}

#if WITH_EDITOR
void ALyraWorldSettings::CheckForErrors()
{
	Super::CheckForErrors();

	FMessageLog MapCheck("MapCheck");

	for (TActorIterator<APlayerStart> PlayerStartIt(GetWorld()); PlayerStartIt; ++PlayerStartIt)
	{
		APlayerStart* PlayerStart = *PlayerStartIt;
		if (IsValid(PlayerStart) && PlayerStart->GetClass() == APlayerStart::StaticClass())
		{
			MapCheck.Warning()
				->AddToken(FUObjectToken::Create(PlayerStart))
				->AddToken(FTextToken::Create(FText::FromString("is a normal APlayerStart, replace with ALyraPlayerStart.")));
		}
	}

	//@TODO: Make sure the soft object path is something that can actually be turned into a primary asset ID (e.g., is not pointing to an experience in an unscanned directory)
}

void ALyraWorldSettings::StopTriggerInvasionAbility()
{
	UWorld* TargetWorld = GetWorld();
	if (TargetWorld && !TargetWorld->IsGameWorld())
	{
		if (GEditor && GEditor->PlayWorld)
		{
			TargetWorld = GEditor->PlayWorld;
		}
	}
	
	if (!TargetWorld || !TargetWorld->IsGameWorld())
	{
		return;
	}

	if (TargetWorld->GetNetMode() == NM_Client)
	{
		UWorld* ServerWorld = nullptr;
		if (GEditor)
		{
			for (const FWorldContext& Context : GEditor->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE)
				{
					UWorld* ContextWorld = Context.World();
					if (ContextWorld && ContextWorld->GetNetMode() != NM_Client)
					{
						ServerWorld = ContextWorld;
						break;
					}
				}
			}
		}

		if (ServerWorld)
		{
			TargetWorld = ServerWorld;
		}
		else
		{
			return;
		}
	}

	int32 CanceledCount = 0;
	int32 CheckedCount = 0;
	int32 RemovedCount = 0;
	for (TActorIterator<ANeonAICharacter> It(TargetWorld); It; ++It)
	{
		ANeonAICharacter* AICharacter = *It;
		if (!IsValid(AICharacter))
		{
			continue;
		}
		++CheckedCount;

		UNeonAIAbilitySystemComponent* ASC = Cast<UNeonAIAbilitySystemComponent>(AICharacter->GetAbilitySystemComponent());
		if (!ASC)
		{
			continue;
		}

		ASC->CancelAbilitiesByFunc(
			[](const ULyraGameplayAbility* LyraAbility, FGameplayAbilitySpecHandle Handle)
			{
				return LyraAbility && LyraAbility->IsA(UNeonAIAbility_TriggerInvasion::StaticClass());
			},
			true
		);

		TArray<FGameplayAbilitySpecHandle> AbilityHandlesToRemove;
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetClass()->IsChildOf(UNeonAIAbility_TriggerInvasion::StaticClass()))
			{
				if (Spec.IsActive())
				{
					++CanceledCount;
				}
				AbilityHandlesToRemove.Add(Spec.Handle);
			}
		}

		for (const FGameplayAbilitySpecHandle& Handle : AbilityHandlesToRemove)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
				++RemovedCount;
			}
		}
	}

	NEON_UE_LOG(this, LogLyraExperience, Display, TEXT("StopTriggerInvasionAbility: checked %d AI, canceled %d abilities, removed %d abilities."), CheckedCount, CanceledCount, RemovedCount);
}
#endif
