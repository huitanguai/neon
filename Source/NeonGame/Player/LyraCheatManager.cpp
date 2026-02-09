// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraCheatManager.h"

#include <AbilitySystem/Abilities/AI/NeonAIAbility_TriggerInvasion.h>

#include "GameFramework/Pawn.h"
#include "LyraPlayerController.h"
#include "LyraDebugCameraController.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Console.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "System/Asset/NeonAssetManager.h"
#include "System/LyraGameData.h"
#include "LyraGameplayTags.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "EnhancedInputSubsystems.h"
#include "LyraLocalPlayer.h"
#include "NeonHeroSkillDefine.h"
#include "Character/LyraHealthComponent.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Character/NeonCharacterDefines.h"
#include "System/LyraSystemStatics.h"
#include "Development/LyraDeveloperSettings.h"
#include "Player/LyraPlayerState.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AI/Spawn/POI/NeonAISpawnPOIActor.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Spawn/Partol/PatrolParty/NeonAISpawnPatrolPartyActor.h"
#include "Character/LyraCharacter.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Messages/LyraVerbMessage.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraHeroComponent.h"
#include "Character/LyraPawnData.h"
#include "Input/LyraInputComponent.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Misc/DefaultValueHelper.h"
#include "AbilitySystem/Abilities/Common/NeonAbilityLogicHelperControllerComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "RootMotion/VMM_Library.h"
#include "Tools/NeonAILogGameSetting.h"
#include "Weapons/NeonGlobalWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "Engine/HitResult.h"
#include "OtherActors/WPStreamingSourceActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "AI/Data/NeonAICharacterConfigDataTable.h"
#include "AI/NeonAISettings.h"
#include "AI/NeonAIConfigAsset.h"
#include "TableExported/RowStruct/NPC_RowStruct.h"
#include "DataRegistrySubsystem.h"
#include "GameplayTagsManager.h"
#include "NavigationSystem.h"
#include "Engine/DataTable.h"
#include "GameModes/LyraGameMode.h"
#include "HAL/IConsoleManager.h"
#include "Player/NeonCheatDebugComponent.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraCheatManager)

static TAutoConsoleVariable<int32> CVarNeonDebugDrawFromServer(
	TEXT("Neon.DebugDrawFromServer"),
	0,
	TEXT("Allow server->client debug draw (single client). 0=off, 1=on"),
	ECVF_Scalability | ECVF_RenderThreadSafe
);

DEFINE_LOG_CATEGORY(LogLyraCheat);

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_Skill_Message_ResetSkillCooldownUI, "Neon.Skill.Message.ResetSkillCooldownUI");

namespace LyraCheat
{
	static const FName NAME_Fixed = FName(TEXT("Fixed"));

	static bool bEnableDebugCameraCycling = false;
	static FAutoConsoleVariableRef CVarEnableDebugCameraCycling(
		TEXT("LyraCheat.EnableDebugCameraCycling"),
		bEnableDebugCameraCycling,
		TEXT("If true then you can cycle the debug camera while running the game."),
		ECVF_Cheat);

	static bool bStartInGodMode = false;
	static FAutoConsoleVariableRef CVarStartInGodMode(
		TEXT("LyraCheat.StartInGodMode"),
		bStartInGodMode,
		TEXT("If true then the God cheat will be applied on begin play"),
		ECVF_Cheat);
};


ULyraCheatManager::ULyraCheatManager()
{
	DebugCameraControllerClass = ALyraDebugCameraController::StaticClass();
}

void ULyraCheatManager::InitCheatManager()
{
	Super::InitCheatManager();

#if WITH_EDITOR
	if (GIsEditor)
	{
		APlayerController* PC = GetOuterAPlayerController();
		for (const FLyraCheatToRun& CheatRow : GetDefault<ULyraDeveloperSettings>()->CheatsToRun)
		{
			if (CheatRow.Phase == ECheatExecutionTime::OnCheatManagerCreated)
			{
				PC->ConsoleCommand(CheatRow.Cheat, /*bWriteToLog=*/ true);
			}
		}
	}
#endif

	if (LyraCheat::bStartInGodMode)
	{
		God();
	}
}

void ULyraCheatManager::BeginDestroy()
{
	if (UWorld* MyWorld = GetWorld())
	{
		MyWorld->GetTimerManager().ClearTimer(ReportCharacterInfoTimerHandle);
	}
	Super::BeginDestroy();
}

UNeonCheatDebugComponent* ULyraCheatManager::GetOrCreateCheatDebugComponent_Server()
{
	APlayerController* PC = GetOuterAPlayerController();
	if (!PC || PC->GetNetMode() == NM_Client)
	{
		return nullptr;
	}

	if (IsValid(CheatDebugDrawComponent))
	{
		return CheatDebugDrawComponent;
	}

	if (UNeonCheatDebugComponent* Existing = PC->FindComponentByClass<UNeonCheatDebugComponent>())
	{
		CheatDebugDrawComponent = Existing;
		return Existing;
	}

	UNeonCheatDebugComponent* NewComponent = NewObject<UNeonCheatDebugComponent>(
		PC,
		UNeonCheatDebugComponent::StaticClass(),
		TEXT("NeonCheatDebugComponent"),
		RF_Transient);
	if (!NewComponent)
	{
		return nullptr;
	}

	// 动态添加到 PlayerController（参照：NewObject + RegisterComponent + AddInstanceComponent）
	PC->AddInstanceComponent(NewComponent);
	NewComponent->RegisterComponent();
	PC->ForceNetUpdate();

	CheatDebugDrawComponent = NewComponent;
	return NewComponent;
}

void ULyraCheatManager::DebugDrawFromServer(int32 Enabled)
{
	APlayerController* PC = GetOuterAPlayerController();
	if (!PC)
	{
		return;
	}

	const bool bCurrent = (PC->GetNetMode() == NM_Client)
		? (CVarNeonDebugDrawFromServer.GetValueOnAnyThread() != 0)
		: bServerToClientDebugDrawEnabled;
	const bool bEnable = (Enabled < 0) ? !bCurrent : (Enabled != 0);
	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.DebugDrawFromServer"));

	// Client: forward to server and enable local visualization gate
	if (PC->GetNetMode() == NM_Client)
	{
		if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC))
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("DebugDrawFromServer %d"), bEnable ? 1 : 0));
		}
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);
		}
		return;
	}

	// Server/Standalone: enable/disable server->client debug draw channel (per player)
	bServerToClientDebugDrawEnabled = bEnable;

	// Set the cvar (client gate controls drawing)
	if (CVar)
	{
		CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);
	}
}

void ULyraCheatManager::DrawDebugSphereOnOwningClient(const FVector& Center, float Radius, int32 Segments, const FLinearColor& Color, float Duration, float Thickness)
{
	APlayerController* PC = GetOuterAPlayerController();
	if (!PC || PC->GetNetMode() == NM_Client)
	{
		return;
	}
	if (!bServerToClientDebugDrawEnabled)
	{
		return;
	}

	UNeonCheatDebugComponent* DebugComponent = GetOrCreateCheatDebugComponent_Server();
	if (IsValid(DebugComponent))
	{
		DebugComponent->ClientDrawDebugSphere(Center, Radius, Segments, Color, Duration, Thickness);
	}
}

void ULyraCheatManager::CheatOutputText(const FString& TextToOutput)
{
#if USING_CHEAT_MANAGER
	// Output to the console.
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->ViewportConsole)
	{
		GEngine->GameViewport->ViewportConsole->OutputText(TextToOutput);
	}

	// Output to log.
	UE_LOG(LogLyraCheat, Display, TEXT("%s"), *TextToOutput);
#endif // USING_CHEAT_MANAGER
}

void ULyraCheatManager::CheatDisplayOnScreen(const FString& TextToDisplay, float DisplayTime, FLinearColor TextColor)
{
#if USING_CHEAT_MANAGER
	if (GEngine)
	{
		FColor DisplayColor = TextColor.ToFColor(true);
		// Use a unique key (based on text hash) to allow updating/replacing the same message
		// This prevents duplicate messages from cluttering the screen
		int32 Key = GetTypeHash(TextToDisplay);
		GEngine->AddOnScreenDebugMessage(Key, DisplayTime, DisplayColor, TextToDisplay);
	}

	// Also output to log for reference.
	UE_LOG(LogLyraCheat, Display, TEXT("[OnScreen] %s"), *TextToDisplay);
#endif // USING_CHEAT_MANAGER
}

void ULyraCheatManager::ClearAllOnScreenDebugMessages()
{
#if USING_CHEAT_MANAGER
	if (GEngine)
	{
		GEngine->ClearOnScreenDebugMessages();
	}
#endif // USING_CHEAT_MANAGER
}

void ULyraCheatManager::ServerCheatCommand(const FString& Cmd)
{
	Cheat(Cmd);
}

void ULyraCheatManager::Cheat(const FString& Msg)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		LyraPC->ServerCheat(Msg.Left(128));
	}
}

void ULyraCheatManager::CheatAll(const FString& Msg)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		LyraPC->ServerCheatAll(Msg.Left(128));
	}
}

void ULyraCheatManager::PlayNextGame()
{
	ULyraSystemStatics::PlayNextGame(this);
}

void ULyraCheatManager::EnableDebugCamera()
{
	Super::EnableDebugCamera();
}

void ULyraCheatManager::DisableDebugCamera()
{
	FVector DebugCameraLocation;
	FRotator DebugCameraRotation;

	ADebugCameraController* DebugCC = Cast<ADebugCameraController>(GetOuter());
	APlayerController* OriginalPC = nullptr;

	if (DebugCC)
	{
		OriginalPC = DebugCC->OriginalControllerRef;
		DebugCC->GetPlayerViewPoint(DebugCameraLocation, DebugCameraRotation);
	}

	Super::DisableDebugCamera();

	if (OriginalPC && OriginalPC->PlayerCameraManager && (OriginalPC->PlayerCameraManager->CameraStyle == LyraCheat::NAME_Fixed))
	{
		OriginalPC->SetInitialLocationAndRotation(DebugCameraLocation, DebugCameraRotation);

		OriginalPC->PlayerCameraManager->ViewTarget.POV.Location = DebugCameraLocation;
		OriginalPC->PlayerCameraManager->ViewTarget.POV.Rotation = DebugCameraRotation;
		OriginalPC->PlayerCameraManager->PendingViewTarget.POV.Location = DebugCameraLocation;
		OriginalPC->PlayerCameraManager->PendingViewTarget.POV.Rotation = DebugCameraRotation;
	}
}

bool ULyraCheatManager::InDebugCamera() const
{
	return (Cast<ADebugCameraController>(GetOuter()) ? true : false);
}

void ULyraCheatManager::EnableFixedCamera()
{
	const ADebugCameraController* DebugCC = Cast<ADebugCameraController>(GetOuter());
	APlayerController* PC = (DebugCC ? ToRawPtr(DebugCC->OriginalControllerRef) : GetOuterAPlayerController());

	if (PC && PC->PlayerCameraManager)
	{
		PC->SetCameraMode(LyraCheat::NAME_Fixed);
	}
}

void ULyraCheatManager::DisableFixedCamera()
{
	const ADebugCameraController* DebugCC = Cast<ADebugCameraController>(GetOuter());
	APlayerController* PC = (DebugCC ? ToRawPtr(DebugCC->OriginalControllerRef) : GetOuterAPlayerController());

	if (PC && PC->PlayerCameraManager)
	{
		PC->SetCameraMode(NAME_Default);
	}
}

bool ULyraCheatManager::InFixedCamera() const
{
	const ADebugCameraController* DebugCC = Cast<ADebugCameraController>(GetOuter());
	const APlayerController* PC = (DebugCC ? ToRawPtr(DebugCC->OriginalControllerRef) : GetOuterAPlayerController());

	if (PC && PC->PlayerCameraManager)
	{
		return (PC->PlayerCameraManager->CameraStyle == LyraCheat::NAME_Fixed);
	}

	return false;
}

void ULyraCheatManager::ToggleFixedCamera()
{
	if (InFixedCamera())
	{
		DisableFixedCamera();
	}
	else
	{
		EnableFixedCamera();
	}
}

void ULyraCheatManager::CycleDebugCameras()
{
	if (!LyraCheat::bEnableDebugCameraCycling)
	{
		return;
	}

	if (InDebugCamera())
	{
		EnableFixedCamera();
		DisableDebugCamera();
	}
	else if (InFixedCamera())
	{
		DisableFixedCamera();
		DisableDebugCamera();
	}
	else
	{
		EnableDebugCamera();
		DisableFixedCamera();
	}
}

void ULyraCheatManager::CycleAbilitySystemDebug()
{
	APlayerController* PC = Cast<APlayerController>(GetOuterAPlayerController());

	if (PC && PC->MyHUD)
	{
		if (!PC->MyHUD->bShowDebugInfo || !PC->MyHUD->DebugDisplay.Contains(TEXT("AbilitySystem")))
		{
			PC->MyHUD->ShowDebug(TEXT("AbilitySystem"));
		}

		PC->ConsoleCommand(TEXT("AbilitySystem.Debug.NextCategory"));
	}
}

void ULyraCheatManager::CancelActivatedAbilities()
{
	if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
	{
		const bool bReplicateCancelAbility = true;
		LyraASC->CancelInputActivatedAbilities(bReplicateCancelAbility);
	}
}

void ULyraCheatManager::AddTagToSelf(FString TagName)
{
	FGameplayTag Tag = LyraGameplayTags::FindTagByString(TagName, true);
	if (Tag.IsValid())
	{
		if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
		{
			LyraASC->AddDynamicTagGameplayEffect(Tag);
		}
	}
	else
	{
		UE_LOG(LogLyraCheat, Display, TEXT("AddTagToSelf: Could not find any tag matching [%s]."), *TagName);
	}
}

void ULyraCheatManager::RemoveTagFromSelf(FString TagName)
{
	FGameplayTag Tag = LyraGameplayTags::FindTagByString(TagName, true);
	if (Tag.IsValid())
	{
		if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
		{
			LyraASC->RemoveDynamicTagGameplayEffect(Tag);
		}
	}
	else
	{
		UE_LOG(LogLyraCheat, Display, TEXT("RemoveTagFromSelf: Could not find any tag matching [%s]."), *TagName);
	}
}

void ULyraCheatManager::DamageSelf(float DamageAmount)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
	{
		ApplySetByCallerDamage(LyraASC, DamageAmount);
	}
}

void ULyraCheatManager::DamageTarget(float DamageAmount)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("DamageTarget %.2f"), DamageAmount));
			return;
		}

		FHitResult TargetHitResult;
		AActor* TargetActor = GetTarget(LyraPC, TargetHitResult);

		if (ULyraAbilitySystemComponent* LyraTargetASC = Cast<ULyraAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor)))
		{
			ApplySetByCallerDamage(LyraTargetASC, DamageAmount);
		}
	}
}

void ULyraCheatManager::ApplySetByCallerDamage(ULyraAbilitySystemComponent* LyraASC, float DamageAmount)
{
	check(LyraASC);

	TSubclassOf<UGameplayEffect> DamageGE = UNeonAssetManager::GetSubclass(ULyraGameData::Get().DamageGameplayEffect_SetByCaller);
	FGameplayEffectSpecHandle SpecHandle = LyraASC->MakeOutgoingSpec(DamageGE, 1.0f, LyraASC->MakeEffectContext());

	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(LyraGameplayTags::SetByCaller_Damage, DamageAmount);
		LyraASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}

void ULyraCheatManager::HealSelf(float HealAmount)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
	{
		ApplySetByCallerHeal(LyraASC, HealAmount);
	}
}

void ULyraCheatManager::HealTarget(float HealAmount)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		FHitResult TargetHitResult;
		AActor* TargetActor = GetTarget(LyraPC, TargetHitResult);

		if (ULyraAbilitySystemComponent* LyraTargetASC = Cast<ULyraAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor)))
		{
			ApplySetByCallerHeal(LyraTargetASC, HealAmount);
		}
	}
}

void ULyraCheatManager::ApplySetByCallerHeal(ULyraAbilitySystemComponent* LyraASC, float HealAmount)
{
	check(LyraASC);

	TSubclassOf<UGameplayEffect> HealGE = UNeonAssetManager::GetSubclass(ULyraGameData::Get().HealGameplayEffect_SetByCaller);
	FGameplayEffectSpecHandle SpecHandle = LyraASC->MakeOutgoingSpec(HealGE, 1.0f, LyraASC->MakeEffectContext());

	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(LyraGameplayTags::SetByCaller_Heal, HealAmount);
		LyraASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}

ULyraAbilitySystemComponent* ULyraCheatManager::GetPlayerAbilitySystemComponent() const
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		return LyraPC->GetLyraAbilitySystemComponent();
	}
	return nullptr;
}

void ULyraCheatManager::DamageSelfDestruct()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(LyraPC->GetPawn()))
		{
			if (PawnExtComp->HasReachedInitState(LyraGameplayTags::InitState_GameplayReady))
			{
				if (ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraPC->GetPawn()))
				{
					HealthComponent->DamageSelfDestruct();
				}
			}
		}
	}
}

void ULyraCheatManager::God()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("God")));
			return;
		}

		if (ULyraAbilitySystemComponent* LyraASC = LyraPC->GetLyraAbilitySystemComponent())
		{
			const FGameplayTag Tag = LyraGameplayTags::Cheat_GodMode;
			const bool bHasTag = LyraASC->HasMatchingGameplayTag(Tag);

			if (bHasTag)
			{
				LyraASC->RemoveDynamicTagGameplayEffect(Tag);
			}
			else
			{
				LyraASC->AddDynamicTagGameplayEffect(Tag);
			}
		}
	}
}

void ULyraCheatManager::UnlimitedHealth(int32 Enabled)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetPlayerAbilitySystemComponent())
	{
		const FGameplayTag Tag = LyraGameplayTags::Cheat_UnlimitedHealth;
		const bool bHasTag = LyraASC->HasMatchingGameplayTag(Tag);

		if ((Enabled == -1) || ((Enabled > 0) && !bHasTag) || ((Enabled == 0) && bHasTag))
		{
			if (bHasTag)
			{
				LyraASC->RemoveDynamicTagGameplayEffect(Tag);
			}
			else
			{
				LyraASC->AddDynamicTagGameplayEffect(Tag);
			}
		}
	}
}

void ULyraCheatManager::ChangeHeroID(FString HeroID)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			if (LyraPS->GetHeroID() == HeroID)
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, old HeroID:%s => new HeroID:%s SameHeroId"), __FUNCTION__, *LyraPS->GetPlayerName(), *LyraPS->GetHeroID().ToString(), *HeroID);
				return;
			}
		}

		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("ChangeHeroID %s"), *HeroID));
			return;
		}

		// Standalone or DedicatedServer
		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, old HeroID:%s => new HeroID:%s"), __FUNCTION__, *LyraPS->GetPlayerName(), *LyraPS->GetHeroID().ToString(), *HeroID);
			LyraPS->SetHeroID(FName(*HeroID));
		}

		if (HeroID.IsNumeric())
		{
			// 更新角色模型
			LyraPC->ServerApplyHero(FCString::Atoi(*HeroID));
		}
	}
}

void ULyraCheatManager::ChangeUltiSkill(FString UltimateSkillID)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("ChangeUltiSkill %s"), *UltimateSkillID));
			return;
		}

		if (UltimateSkillID.IsNumeric())
		{
			// 直接修改角色技能
			if (UNeonPlayerRespawnComponent* PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, UltimateSkillID:%s "), __FUNCTION__, *UltimateSkillID);
				PlayerRespawnComp->ChangeHeroSkill(ENeonHeroSkillType::HST_Ultimate, FCString::Atoi(*UltimateSkillID));
			}
		}
	}
}

void ULyraCheatManager::StreamingAndSetHeroLocation(const FString& Msg)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		FString Cheat = TEXT("InternalStreamingAndSetHeroLocation ") + Msg.Left(128);
		LyraPC->ConsoleCommand(Cheat);
	}
}

void ULyraCheatManager::InternalStreamingAndSetHeroLocation(double X, double Y, double Z, bool bUseNavigation, bool bNoCheck)
{
	UE_LOG(LogLyraCheat, Log, TEXT("InternalStreamingAndSetHeroLocation X=%f Y=%f Z=%f bUseNavigation=%d bNoCheck=%d"), X, Y, Z, bUseNavigation, bNoCheck);
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (GetWorld())
		{
			FActorSpawnParameters SpawnInfo;
			SpawnInfo.Owner = LyraPC;
			if (AWPStreamingSourceActor* StreamingSourceActor = GetWorld()->SpawnActor<AWPStreamingSourceActor>(FVector(X, Y, Z), FRotator(), SpawnInfo))
			{
				StreamingSourceActor->OnWPStreamingComplete.AddDynamic(this, &ULyraCheatManager::OnStreamCompleteForSetLocation);
			}
		}
	}
}

void ULyraCheatManager::OnStreamCompleteForSetLocation(const FVector& Location)
{
	const FString Msg = FString::Printf(TEXT("%f %f %f %s %s"),
		Location.X,
		Location.Y,
		Location.Z,
		TEXT("true"),
		TEXT("false"));

	SetHeroLocation(Msg);
}


void ULyraCheatManager::SetHeroLocation(const FString& Msg)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		FString Cheat = TEXT("InternalSetHeroLocation ") + Msg.Left(128);
		LyraPC->ServerCheat(Cheat); //发一份给服务器
		LyraPC->ConsoleCommand(Cheat); //客户端自己也执行一份
	}
}

void ULyraCheatManager::SetLogCategoryAndLevel(const FString& cmd)
{
	StaticExec(GetWorld(), *cmd);
}

void ULyraCheatManager::InternalSetHeroLocation(double X, double Y, double Z, bool bUseNavigation, bool bNoCheck)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		ENetMode NetMode = LyraPC->GetNetMode();
		UE_LOG(LogLyraCheat, Log, TEXT("SetHeroLocation X=%f Y=%f Z=%f bUseNavigation=%d bNoCheck=%d NetModeText=%d HasAuthority=%d"), X, Y, Z, bUseNavigation, bNoCheck, NetMode, LyraPC->HasAuthority());
		if (!LyraPC->HasAuthority())
		{
			//可能用了这个,会导致也使用客户端坐标校验,先不管权限了
			//UCharacterMovementComponent::bIgnoreClientMovementErrorChecksAndCorrection
			//return;
		}
		//FText NetModeText = ::StaticEnum<ENetMode>()->GetDisplayNameTextByValue(NetMode);
		ACharacter* Pawn = LyraPC->GetCharacter();
		
		if (Pawn)
		{
			UE_LOG(LogLyraCheat, Log, TEXT("SetHeroLocation Pawn=%s"), *Pawn->GetActorLocation().ToString());
			FVector LocalNewLocation(X, Y, Z);
			if (bUseNavigation)
			{
				if (UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(GetWorld()))
				{
					ANavigationData* NavData = NavSystemV1->GetDefaultNavDataInstance();
					FNavLocation LocalNavLocation;
					if ((NavData && NavData->ProjectPoint(LocalNewLocation, LocalNavLocation, INVALID_NAVEXTENT)) ||
						NavSystemV1->ProjectPointToNavigation(LocalNewLocation, LocalNavLocation))
					{
						LocalNewLocation = LocalNavLocation.Location;
						LocalNewLocation.Z += 100;
					}
				}
			}
			else
			{
			}
			if (UCharacterMovementComponent* MoveComp = Pawn->GetCharacterMovement())
			{
				bool LocalBackup1 = MoveComp->bIgnoreClientMovementErrorChecksAndCorrection;
				bool LocalBackup2 = MoveComp->bServerAcceptClientAuthoritativePosition;

				MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = false;
				MoveComp->bServerAcceptClientAuthoritativePosition = false;
				// 这是关键：立即停止所有移动计算和物理效果
				MoveComp->StopMovementImmediately();

				// 将速度和加速度归零，防止下一帧基于这些值继续移动
				MoveComp->Velocity = FVector::ZeroVector;

				// 清除任何累积的力或挂起的移动输入
				MoveComp->PendingLaunchVelocity = FVector::ZeroVector;

				MoveComp->StopMovementKeepPathing();
				MoveComp->StopActiveMovement();


				if (Pawn->TeleportTo(LocalNewLocation, Pawn->GetActorRotation(), false, bNoCheck))
				{
					Pawn->SetActorLocation(LocalNewLocation, false, nullptr, ETeleportType::ResetPhysics);
					Pawn->ForceNetUpdate();
				}

				MoveComp->bIgnoreClientMovementErrorChecksAndCorrection = LocalBackup1;
				MoveComp->bServerAcceptClientAuthoritativePosition = LocalBackup2;
			}
			UE_LOG(LogLyraCheat, Log, TEXT("SetHeroLocation LocalNewLocation=%s Pawn=%s"), *LocalNewLocation.ToString(), *Pawn->GetActorLocation().ToString());
		}
	}
}

void ULyraCheatManager::SwitchReplaceSkill(FString NewIndex)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("SwitchReplaceSkill %s"), *NewIndex));
			return;
		}

		if (NewIndex.IsNumeric())
		{
			if (UNeonPlayerRespawnComponent* PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
			{
				// 切换角色替换技能
				PlayerRespawnComp->SwitchReplaceableSkill(FCString::Atoi(*NewIndex));
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, NewIndex:%s "), __FUNCTION__, *NewIndex);
			}
		}

		// 根据替换技能配置刷新角色模型, HeroID保持不变
		// if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		// {
		// 	LyraPC->ServerApplyHero(FCString::Atoi(*LyraPS->GetHeroID().ToString()), false);
		// }
	}
}

void ULyraCheatManager::CheatTestSpawnAI(const FGameplayTag& AssetTag, int32 Count, float RandomDistance)
{
	UWorld* World = GetWorld();
	if (World)
	{
		UNeonAISpawnSubsystem* AISpawnSubsystem = World->GetSubsystem<UNeonAISpawnSubsystem>();
		if (AISpawnSubsystem)
		{
			AISpawnSubsystem->SpawnAI_GM(AssetTag, Count, RandomDistance);
		}
	}
}

void ULyraCheatManager::TogglePersonalUnlimitedAmmo(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("TogglePersonalUnlimitedAmmo %s"), bEnable ? TEXT("true") : TEXT("false")));
		}


		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			LyraPS->SetShootWeaponUnlimitedBullet(bEnable);
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, PersonalUnlimitedAmmo: %s"),
			       __FUNCTION__,
			       *LyraPS->GetPlayerName(),
			       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
		}
	}
}

void ULyraCheatManager::ToggleGlobalUnlimitedAmmo(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ToggleGlobalUnlimitedAmmo %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Weapon.GlobalShootWeaponUnlimitBullet"));
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, GlobalUnlimitedAmmo: %s"),
					   __FUNCTION__,
					   *LyraPS->GetPlayerName(),
					   bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::TestChangeToEmptyHand(bool bForceChangeOldToBack)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (ULyraEquipmentManagerComponent* EquipmentManagerComponent = PlayerCharacter->GetEquipmentManagerComponent())
			{
				EquipmentManagerComponent->ChangePlayerToEmptyHand(bForceChangeOldToBack);
			}
		}
	}
}

void ULyraCheatManager::TogglePersonalUnlimitedSpareAmmo(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("TogglePersonalUnlimitedSpareAmmo %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			LyraPS->SetShootWeaponUnlimitedSpareBullet(bEnable);
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, PersonalUnlimitedSpareAmmo: %s"),
				   __FUNCTION__,
				   *LyraPS->GetPlayerName(),
				   bEnable ? TEXT("Enabled") : TEXT("Disabled"));
		}
	}
}

void ULyraCheatManager::ToggleGlobalUnlimitedSpareAmmo(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ToggleGlobalUnlimitedSpareAmmo %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Weapon.GlobalShootWeaponUnlimitSpareBullet"));
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, GlobalUnlimitedSpareAmmo: %s"),
					   __FUNCTION__,
					   *LyraPS->GetPlayerName(),
					   bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::AddAmmoBox(int32 index, int32 Count)
{
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset)
	{
		return;
	}

	if (GlobalWeaponDataAsset->LightBulletLevelPriority.Num() <= index)
	{
		return;
	}
	if (GlobalWeaponDataAsset->HeavyBulletLevelPriority.Num() <= index)
	{
		return;
	}

	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (UNeonBackpackComponent* NeonBC = PlayerCharacter->GetBackpackComponent())
			{
				NeonBC->AddItemEntryByID(GlobalWeaponDataAsset->LightBulletLevelPriority[index], Count, EInventoryChangeReason::GM);
				NeonBC->AddItemEntryByID(GlobalWeaponDataAsset->HeavyBulletLevelPriority[index], Count, EInventoryChangeReason::GM);
			}
		}
	}
}

void ULyraCheatManager::SetPersonalShootWeaponDamageRate(float NewRate)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("SetPersonalShootWeaponDamageRate %f"), NewRate));
		}

		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			LyraPS->SetShootWeaponDamageRate(NewRate);
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, PersonalShootWeaponDamageRate: %f"),
				   __FUNCTION__,
				   *LyraPS->GetPlayerName(),
				   NewRate);
		}
	}
}

void ULyraCheatManager::ToggleCrossHairPredictLogic(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (UNeonWeaponStateComponent* NeonWSC = PlayerCharacter->GetWeaponStateComponent())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(NeonWSC->GetActiveEquipItemInstance()))
				{
					if (UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						WeaponDataAsset->CrossHairAdjustBulletPredictLocation = bEnable;
					}
				}
			}
		}
	}
}

void ULyraCheatManager::ToggleCrossHairNoAimSpecialLogic(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (UNeonWeaponStateComponent* NeonWSC = PlayerCharacter->GetWeaponStateComponent())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(NeonWSC->GetActiveEquipItemInstance()))
				{
					if (UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						WeaponDataAsset->CrossHairAdjustBulletPredictLocationNoAimSpecialLogic = bEnable;
					}
				}
			}
		}
	}
}

void ULyraCheatManager::TestChangeCurrentMagazineItemID(int32 ItemID)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("TestChangeCurrentMagazineItemID %d"), ItemID));
			return;
		}

		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (UNeonWeaponStateComponent* NeonWSC = PlayerCharacter->GetWeaponStateComponent())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(NeonWSC->GetActiveEquipItemInstance()))
				{
					ShootWeaponInstance->ChangeCurrentMagazineItemID(ItemID);
				}
			}
		}
	}
}

void ULyraCheatManager::ResetAllSkillCoolDowns()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// 重置技能UI冷却显示
			if (UGameplayMessageSubsystem::HasInstance(LyraPC))
			{
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(LyraPC);

				FLyraVerbMessage VerbMessage;
				MessageSubsystem.BroadcastMessage(TAG_Neon_Skill_Message_ResetSkillCooldownUI, VerbMessage);
			}

			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("ResetAllSkillCoolDowns")));
			return;
		}

		if (const ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if (ULyraAbilitySystemComponent* LyraASC = PlayerCharacter->GetLyraAbilitySystemComponent())
			{
				const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
				if (ensure(GlobalSettings))
				{
					TArray<FGameplayAbilitySpec>& ActivatableAbilities = LyraASC->GetActivatableAbilities();
					for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities)
					{
						if (AbilitySpec.Ability && AbilitySpec.Ability->GetCooldownTags())
						{
							FGameplayTagContainer EffectTags;
							EffectTags.AddTag(GlobalSettings->EffectTag_Cooldown);
							EffectTags.AppendTags(AbilitySpec.Ability->GetCooldownTags() == nullptr ? FGameplayTagContainer() : *AbilitySpec.Ability->GetCooldownTags());
							FGameplayEffectQuery EffectQuery = FGameplayEffectQuery::MakeQuery_MatchAllEffectTags(EffectTags);
							LyraASC->RemoveActiveEffects(EffectQuery);
						}
					}
				}
			}
		}
	}
}

void ULyraCheatManager::EnableInfiniteCooldownAndCharges(bool bEnable)
{
	ResetAllSkillCoolDowns();

	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (LyraPC == nullptr)
		return;

	// 定义一个Lambda，封装核心逻辑
	auto AddOrRemoveInfiniteCooldownTag = [&](const APlayerController* TargetPC)
	{
		if (TargetPC == nullptr) return;

		if (const ALyraCharacter* PlayerCharacter = TargetPC->GetPawn<ALyraCharacter>())
		{
			if (ULyraAbilitySystemComponent* LyraAsc = PlayerCharacter->GetLyraAbilitySystemComponent())
			{
				const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
				if (ensure(GlobalSettings))
				{
					const FGameplayTag& NoCooldownTag = GlobalSettings->Ability_NoCooldown;
					if (bEnable)
					{
						LyraAsc->AddLooseGameplayTag(NoCooldownTag);
					}
					else
					{
						LyraAsc->RemoveLooseGameplayTag(NoCooldownTag);
					}
				}
			}
		}
	};

	// 在客户端执行Lambda
	AddOrRemoveInfiniteCooldownTag(LyraPC);

	// 如果是客户端，通知服务器
	if (LyraPC->GetNetMode() == NM_Client)
	{
		FString Command = FString::Printf(TEXT("EnableInfiniteCooldownAndCharges %s"), bEnable ? TEXT("true") : TEXT("false"));
		LyraPC->ServerCheat(Command);
	}
}

void ULyraCheatManager::ChangeHeroSpeed(float Speed)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPC->GetCharacter());
		if (nullptr == LyraCharacter)
		{
			return;
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr == LyraCharacterMovementComponent)
		{
			return;
		}

		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraCharacterMovementComponent->GMMaxSpeed = Speed;
			LyraPC->ServerCheat(FString::Printf(TEXT("ChangeHeroSpeed %f"), Speed));
			return;
		}

		LyraCharacterMovementComponent->GMMaxSpeed = Speed;
	}
}

void ULyraCheatManager::ClearAllMonster()
{
	UWorld* World = GetWorld();
	if (World)
	{
		UClass* ActorClass = ANeonAICharacter::StaticClass();
		for (TActorIterator<ANeonAICharacter> It(World, ActorClass); It; ++It)
		{
			ANeonAICharacter* Actor = *It;
			if (IsValid(Actor))
			{
				Actor->KillSelf(TEXT("ULyraCheatManager::ClearAllMonster()"));
			}
		}
	}
}

void ULyraCheatManager::ChangePOIState(const FString& POINameOrId, const FName& Function, const FString& Args)
{
	UWorld* World = GetWorld();
	if (World)
	{
		TArray<FString> Tokens;
		Args.ParseIntoArrayWS(Tokens);
		if (Tokens.IsEmpty())
		{
			Tokens.Add(FString(TEXT("true")));
		}

		UClass* ActorClass = ANeonAIBasePOIActor::StaticClass();
		if (POINameOrId.Equals("SpawnPOI"))
		{
			ActorClass = ANeonAISpawnPOIActor::StaticClass();
		}
		else if (POINameOrId.Equals("ProcessPOI"))
		{
			ActorClass = ANeonAIProcessPOIActor::StaticClass();
		}
		else if (POINameOrId.Equals("AllPOI"))
		{
			ActorClass = ANeonAIBasePOIActor::StaticClass();
		}
		else if (POINameOrId.Equals("PatrolActor"))
		{
			ActorClass = ANeonAISpawnPatrolPartyActor::StaticClass();
		}
		if (ActorClass && ActorClass->IsChildOf(ANeonAIBasePOIActor::StaticClass()))
		{
			int32 ActorId = FCString::Atoi(*POINameOrId);
			for (TActorIterator<ANeonAIBasePOIActor> It(World, ActorClass); It; ++It)
			{
				ANeonAIBasePOIActor* Actor = *It;
				if (IsValid(Actor))
				{
					if ((ActorId == 0) || (ActorId > 0 && Actor->ActorId == ActorId))
					{
						UFunction* LocalCallFunction = Actor->FindFunctionChecked(Function);
						if (Function.IsEqual("SetFlowActive") && Tokens.Num() > 1)
						{
							struct
							{
								FName FlowName;
								bool bBoolean;
							} LocalParams;

							LocalParams.FlowName = FName(Tokens[0]);
							LocalParams.bBoolean = Tokens[1].ToBool();
							Actor->ProcessEvent(LocalCallFunction, &LocalParams);
						}
						else
						{
							struct
							{
								bool bBoolean;
							} LocalParams;

							LocalParams.bBoolean = Tokens[0].ToBool();
							Actor->ProcessEvent(LocalCallFunction, &LocalParams);
						}
					}
				}
			}
		}
		if (ActorClass && ActorClass->IsChildOf(ANeonAISpawnPatrolPartyActor::StaticClass()))
		{
			for (TActorIterator<ANeonAISpawnPatrolPartyActor> It(World, ActorClass); It; ++It)
			{
				ANeonAISpawnPatrolPartyActor* Actor = *It;
				if (IsValid(Actor))
				{
					struct
					{
						bool bBoolean;
					} LocalParams;

					LocalParams.bBoolean = Tokens[0].ToBool();
					UFunction* LocalCallFunction = Actor->FindFunctionChecked(Function);
					Actor->ProcessEvent(LocalCallFunction, &LocalParams);
				}
			}
		}
	}
}

void ULyraCheatManager::AddUltimateCharges()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("AddUltimateCharges")));
			return;
		}


		if (UNeonSkillBarComponent* SkillBarComponent = LyraPC->FindComponentByClass<UNeonSkillBarComponent>())
		{
			SkillBarComponent->PickupRecoverUltCharges();
		}
	}
}

void ULyraCheatManager::ToggleUnlimitSkillItemCost(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ToggleUnlimitSkillItemCost %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Item.UnlimitSkillItemCost"));
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, UnlimitSkillItemCost: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::ToggleTopDownMode(bool bEnable) const
{
#if !UE_BUILD_SHIPPING
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		// 如果是客户端，使用ServerCheat发送命令到服务器
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ToggleTopDownMode %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPC->GetCharacter());
		if (nullptr == LyraCharacter)
		{
			return;
		}

		ULyraAbilitySystemComponent* LyraASC = LyraCharacter->GetLyraAbilitySystemComponent();
		ULyraPawnExtensionComponent* PawnExtComp = LyraCharacter->FindComponentByClass<ULyraPawnExtensionComponent>();
		if (!LyraASC || !PawnExtComp)
		{
			return;
		}

		const ULyraPawnData* CurrentPawnData = PawnExtComp->GetPawnData<ULyraPawnData>();
		const ULyraPawnData* TopDownPawnData = LoadObject<ULyraPawnData>(nullptr, TEXT("/Game/Gameplay/AI/Test/TopDown3C/DA_TopDownPawnData.DA_TopDownPawnData"));
		const ULyraPawnData* TargetPawnData = bEnable ? TopDownPawnData : CurrentPawnData;
		const ULyraPawnData* PrevPawnData = bEnable ? CurrentPawnData : TopDownPawnData;

		if (PrevPawnData)
		{
			// 技能相关操作只在服务器执行
			if (LyraPC->GetNetMode() != NM_Client)
			{
				// 1. 移除当前的技能
				for (const ULyraAbilitySet* AbilitySet : PrevPawnData->AbilitySets)
				{
					if (AbilitySet)
					{
						FLyraAbilitySet_GrantedHandles* GrantedHandles = LyraCharacter->GrantedAbilitySets.Find(AbilitySet);
						if (GrantedHandles)
						{
							AbilitySet->RemoveFromAbilitySystem(LyraASC, GrantedHandles);
						}
					}
				}

				// 2. 清除旧的映射
				LyraCharacter->GrantedAbilitySets.Empty();

				// 3. 添加新的技能集并保存句柄
				TMap<TObjectPtr<const ULyraAbilitySet>, FLyraAbilitySet_GrantedHandles> NewGrantedAbilitySets;
				for (const ULyraAbilitySet* AbilitySet : TargetPawnData->AbilitySets)
				{
					if (AbilitySet)
					{
						FLyraAbilitySet_GrantedHandles& GrantedHandles = NewGrantedAbilitySets.Add(AbilitySet);
						AbilitySet->GiveToAbilitySystem(LyraASC, &GrantedHandles);
					}
				}

				// 4. 移动新的映射到角色的GrantedAbilitySets
				LyraCharacter->GrantedAbilitySets = MoveTemp(NewGrantedAbilitySets);
			}

			// 以下操作在本地执行
			// 设置新的PawnData
			PawnExtComp->SetPawnData(TargetPawnData);

			// 更新输入绑定
			if (ULyraHeroComponent* HeroComponent = LyraCharacter->FindComponentByClass<ULyraHeroComponent>())
			{
				InitializePlayerInputForMode(HeroComponent, LyraCharacter->InputComponent, bEnable, TargetPawnData, PrevPawnData);
			}

			// 更新相机和UI状态
			if (bEnable)
			{
				LyraASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(FName("Camera.TopDown")));
				LyraPC->bShowMouseCursor = true;
				LyraPC->SetInputMode(FInputModeGameAndUI());
			}
			else
			{
				LyraASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(FName("Camera.TopDown")));
				LyraPC->bShowMouseCursor = false;
				LyraPC->SetInputMode(FInputModeGameOnly());
			}
		}
	}
#endif
}

void ULyraCheatManager::InitializePlayerInputForMode(ULyraHeroComponent* HeroComponent, UInputComponent* PlayerInputComponent, bool bTopDownMode, const ULyraPawnData* PawnData,
                                                     const ULyraPawnData* PrevPawnData) const
{
	if (!HeroComponent || !PlayerInputComponent)
	{
		return;
	}

	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (!LyraPC)
	{
		return;
	}

	const ULyraLocalPlayer* LP = Cast<ULyraLocalPlayer>(LyraPC->GetLocalPlayer());
	if (!LP)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	ULyraInputComponent* LyraIC = Cast<ULyraInputComponent>(PlayerInputComponent);
	if (!LyraIC)
	{
		return;
	}

	if (!PawnData || !PawnData->InputConfig)
	{
		return;
	}

	if (PrevPawnData)
	{
		if (PrevPawnData->InputConfig)
		{
			for (FLyraInputAction AbilityInputAction : PrevPawnData->InputConfig->AbilityInputActions)
			{
				LyraIC->RemoveNativeActionBindings(AbilityInputAction.InputTag);
			}
		}
	}

	if (const ULyraInputConfig* InputConfig = PawnData->InputConfig)
	{
		LyraIC->RemoveNativeActionBindings(UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove());
		LyraIC->RemoveNativeActionBindings(UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookMouse());
		LyraIC->RemoveNativeActionBindings(UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookStick());

		TArray<uint32> BindHandles;
		LyraIC->BindAllAbilityActions(InputConfig, HeroComponent, &ULyraHeroComponent::Input_AbilityInputTagTriggered,
		                              &ULyraHeroComponent::Input_AbilityInputTagStarted, &ULyraHeroComponent::Input_AbilityInputTagOngoing,
		                              &ULyraHeroComponent::Input_AbilityInputTagCanceled, &ULyraHeroComponent::Input_AbilityInputTagCompleted, BindHandles);

		if (bTopDownMode)
		{
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(), ETriggerEvent::Triggered, HeroComponent, &ULyraHeroComponent::Input_TopDownMove, false);
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(), ETriggerEvent::Completed, HeroComponent, &ULyraHeroComponent::Input_TopDownMove, false);
		}
		else
		{
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(), ETriggerEvent::Triggered, HeroComponent, &ULyraHeroComponent::Input_MoveEx, false);
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(), ETriggerEvent::Completed, HeroComponent, &ULyraHeroComponent::Input_MoveEx, false);
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookMouse(), ETriggerEvent::Triggered, HeroComponent, &ULyraHeroComponent::Input_LookMouseOrStickEx, false);
			LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookStick(), ETriggerEvent::Triggered, HeroComponent, &ULyraHeroComponent::Input_LookMouseOrStickEx, false);
		}
	}
}

void ULyraCheatManager::ToggleUnlimitEnergy(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ToggleUnlimitEnergy %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Player.UnlimitEnergy"));
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, UnlimitEnergy: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::ChangeWeaponByID(int32 WeaponID)
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (!LyraPC)
	{
		return;
	}
	if (LyraPC->GetNetMode() == NM_Client)
	{
		LyraPC->ServerCheat(FString::Printf(TEXT("ChangeWeaponByID %d"), WeaponID));
		return;
	}

	ALyraCharacter* ReceCharacter = Cast<ALyraCharacter>(LyraPC->GetPawn());
	if (!IsValid(ReceCharacter))
	{
		return;
	}
	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		return;
	}

	ULyraQuickBarComponent* QuickBar = LyraPC->FindComponentByClass<ULyraQuickBarComponent>();
	if (!IsValid(QuickBar))
	{
		return;
	}

	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(WeaponID);
	if (nullptr == ItemData)
	{
		return;
	}

	// 获取武器可拾取道具所对应的槽位
	int32 SlotIndex = 0;
	if (ItemData->InventoryItemDefinition)
	{
		if (ULyraInventoryItemDefinition* ItemCDO = ItemData->InventoryItemDefinition->GetDefaultObject<ULyraInventoryItemDefinition>())
		{
			SlotIndex = ItemCDO->QuickBarSlotIndex;
		}
	}

	TArray<ULyraInventoryItemInstance*> Slots = QuickBar->GetSlots();
	if (Slots.IsValidIndex(SlotIndex) && IsValid(Slots[SlotIndex]))
	{
		QuickBar->RemoveItemFromSlot(SlotIndex);
		IMC->RemoveItemInstance(Slots[SlotIndex]);
	}

	ULyraInventoryItemInstance* NewInstance = IMC->AddItemByConfigID(WeaponID, 1, EInventoryChangeReason::PickUp);
	QuickBar->AddItemToSlot(SlotIndex, NewInstance);
	// QuickBar->SetActiveSlotIndex(SlotIndex);

	// 修改武器道具挂载表
	if (UNeonPlayerRespawnComponent* PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
	{
		PlayerRespawnComp->ChangeWeaponItemID(WeaponID, SlotIndex);
	}
}

void ULyraCheatManager::AutoSkipStartVideo(bool bEnable)
{
	OnAutoSkipStartVideoDelegate.Broadcast(bEnable);
}

void ULyraCheatManager::AutoSkipStartVideoLog(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		// 如果是客户端，使用ServerCheat发送命令到服务器
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("AutoSkipStartVideo %s"), bEnable ? TEXT("true") : TEXT("false")));
		}
	}
}

void ULyraCheatManager::ApplyDamageToSelf(int32 DamageValue, int32 HitVal)
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (!LyraPC)
	{
		return;
	}
	if (LyraPC->GetNetMode() == NM_Client)
	{
		LyraPC->ServerCheat(FString::Printf(TEXT("ApplyDamageToSelf %d %d"), DamageValue, HitVal));
		return;
	}

	ALyraCharacter* ReceCharacter = Cast<ALyraCharacter>(LyraPC->GetPawn());
	if (!IsValid(ReceCharacter))
	{
		return;
	}

	FNeonDamageContext DamageContext;
	DamageContext.DamageCausersAddtional = nullptr;
	DamageContext.DamageHitResult = FHitResult();
	DamageContext.Instigator = ReceCharacter;
	DamageContext.DamageCauser = ReceCharacter;

	DamageContext.Damage = DamageValue;

	FNeonCommonDamageConfig DamageConfig;
	DamageConfig.HitVal = HitVal;
	DamageContext.CommonDamageInfo = DamageConfig;
	UNeonHitCommon::ApplyDamage(ReceCharacter, DamageContext);
}

void ULyraCheatManager::OpenWeaponDebugPanel()
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (!LyraPC)
	{
		return;
	}
	if (LyraPC->GetNetMode() == NM_Client)
	{
		LyraPC->ConsoleCommand(TEXT("ShowDebug NeonWeapon"));
		LyraPC->ServerCheat(FString::Printf(TEXT("Weapon.ShootWepaonDrawPanelDebug 1")));
	}
}

void ULyraCheatManager::SimulateAddKillCount(int32 KillCount)
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController());
	if (!LyraPC)
	{
		return;
	}

	ALyraCharacter* ReceCharacter = Cast<ALyraCharacter>(LyraPC->GetPawn());
	if (!IsValid(ReceCharacter))
	{
		return;
	}

	UNeonWeaponStateComponent* WeaponStateComponent = ReceCharacter->GetWeaponStateComponent();
	if (!IsValid(WeaponStateComponent))
	{
		return;
	}

	for (int32 i = 0; i < KillCount; i++)
	{
		WeaponStateComponent->OnWeaponKillTarget.Broadcast(nullptr, nullptr);
	}
}

void ULyraCheatManager::ToggleToolLog(bool bEnable)
{
	if (GetWorld())
	{
		if (bEnable)
		{
			GetWorld()->Exec(GetWorld(), TEXT("log LogTool displayall"));
			CheatOutputText(TEXT("ToolLog screen display: ENABLED"));
		}
		else
		{
			GetWorld()->Exec(GetWorld(), TEXT("log LogTool nodisplay"));
			CheatOutputText(TEXT("ToolLog screen display: DISABLED"));
		}
	}
}

void ULyraCheatManager::EnableNeonAISpawn(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("EnableNeonAISpawn %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.AI.Spawn.EnableSpawnAI"));
		if (CVar)
		{
			CVar->Set(bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, EnableNeonAISpawn: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::SetNeonAISpawnMaxNum(FString MaxNum)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("SetNeonAISpawnMaxNum %s"), *MaxNum));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.AI.Spawn.MaxSpawnNum"));
		if (CVar)
		{
			int32 MaxNumInt = FCString::Atoi(*MaxNum);
			CVar->Set(MaxNumInt, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, SetNeonAISpawnMaxNum: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       *MaxNum);
			}
		}
	}
}

void ULyraCheatManager::SetSprintMode(int Value)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		LyraPC->ServerSetSprintMode(Value);
	}
}

void ULyraCheatManager::SetEnableAIHatredTargetSelection(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("SetEnableAIHatredTargetSelection %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.AI.Hatred.ForceBlockAllHatredTargetSelection"));
		if (CVar)
		{
			// 反向设置
			CVar->Set(!bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, SetEnableAIHatredTargetSelection: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}
void ULyraCheatManager::StopAllInvasion()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(TEXT("StopAllInvasion"));
			return;
		}
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 CanceledCount = 0;
	int32 CheckedCount = 0;
	int32 RemovedCount = 0;
	for (TActorIterator<ANeonAICharacter> It(World); It; ++It)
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

		TArray<FGameplayAbilitySpecHandle> AbilityHandlesToRemove;
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			const UGameplayAbility* Ability = Spec.Ability;
			if (Ability && Ability->IsA(UNeonAIAbility_TriggerInvasion::StaticClass()))
			{
				if (Spec.IsActive())
				{
					++CanceledCount;
				}
				AbilityHandlesToRemove.Add(Spec.Handle);
			}
		}

		ASC->CancelAbilitiesByFunc(
			[](const ULyraGameplayAbility* LyraAbility, FGameplayAbilitySpecHandle Handle)
			{
				return LyraAbility && LyraAbility->IsA(UNeonAIAbility_TriggerInvasion::StaticClass());
			},
			true
		);

		for (const FGameplayAbilitySpecHandle& Handle : AbilityHandlesToRemove)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
				++RemovedCount;
			}
		}
	}

	UE_LOG(LogLyraCheat, Display, TEXT("StopAllInvasion: checked %d AI, canceled %d abilities, removed %d abilities."), CheckedCount, CanceledCount, RemovedCount);
}

void ULyraCheatManager::SetEnableAILogic(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("SetEnableAILogic %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		static IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.AI.Behavior.ForceStopAILogic"));
		if (CVar)
		{
			// 反向设置
			CVar->Set(!bEnable ? 1 : 0, ECVF_SetByConsole);

			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, SetEnableAILogic: %s"),
				       __FUNCTION__,
				       *LyraPS->GetPlayerName(),
				       bEnable ? TEXT("Enabled") : TEXT("Disabled"));
			}
		}
	}
}

void ULyraCheatManager::OpenGMPanel(bool bEnable)
{
	OnOpenGMPanelDelegate.Broadcast(bEnable);
}

void ULyraCheatManager::LocalDS(bool bEnable)
{
	OnLocalDSDelegate.Broadcast(bEnable);
}

void ULyraCheatManager::SetPIERunDS(bool bEnable)
{
	OnSetPIERunDSDeleagte.Broadcast(bEnable);
}

void ULyraCheatManager::QuitMatch(bool bEnable)
{
	OnQuitMatchDeleagte.Broadcast(bEnable);
}


void ULyraCheatManager::GameServerCheat(FString InCmd, FString InArgs)
{
	OnGameServerCheatDeleagte.Broadcast(InCmd, InArgs);
}

void ULyraCheatManager::ReportBasicCharacterInfo(ALyraCharacter* PlayerCharacter)
{
	if (nullptr != PlayerCharacter)
	{
		UE_LOG(LogLyraCheat, Display, TEXT("角色信息: %s"), *PlayerCharacter->GetPawnStateInfoString());
	}

	UNeonCharacterMovementComponentBase* CharacterMovementComponentPtr = Cast<UNeonCharacterMovementComponentBase>(PlayerCharacter->GetCharacterMovement());
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = PlayerCharacter->GetLyraAbilitySystemComponent();

	if (CharacterMovementComponentPtr && LyraAbilitySystemComponent)
	{
		FString MovementModeString = UEnum::GetValueAsString(CharacterMovementComponentPtr->MovementMode);
		const FGameplayTagContainer& OwnedExplicitTags = LyraAbilitySystemComponent->GetOwnedGameplayTags();
		const FGameplayTagContainer& BlockedAbilityTags = LyraAbilitySystemComponent->GetBlockedAbilityTags();

		FString NeonCharacterStateStr = PlayerCharacter->GetNeonCharacterState().ToString();

		FString Message = FString::Printf(TEXT(
			"角色动画状态信息:\n"
			"Role: %s, Name: %s\n"
			"位置: %s, 旋转: %s\n"
			"移动模式: %s\n"
			"InputRotation: %s, LastInputRotation: %s\n"
			"CharacterInputState->bHoldSprint: %d, bInputPressSprint: %d\n"
			"NeonCharacterState-->Current-->GaitMode: %s, RotationMode: %s, Stance: %s\n"
			"NeonCharacterState-->Desired-->GaitMode: %s, RotationMode: %s, Stance: %s\n"
			"速度: %s, 2D速度: %.2f, 速度大小: %.2f\n"
			"%s\n"
			"ASC->OwnedExplicitTags: %s\n"
			"ASC->BlockedAbilityTags: %s\n"),
		                                  *UVMM_Library::GetRoleName(PlayerCharacter),
		                                  *PlayerCharacter->GetName(),
		                                  *PlayerCharacter->GetActorLocation().ToString(),
		                                  *PlayerCharacter->GetActorRotation().ToString(),
		                                  *MovementModeString,
		                                  *CharacterMovementComponentPtr->InputRotation.ToString(),
		                                  *CharacterMovementComponentPtr->LastInputRotation.ToString(),
		                                  PlayerCharacter->bHoldSprint ? 1 : 0, PlayerCharacter->bInputPressSprint ? 1 : 0,
		                                  *PlayerCharacter->GetCurrentGaitGameplayTag().ToString(),
		                                  *PlayerCharacter->GetCurrentRotationModeGameplayTag().ToString(),
		                                  *PlayerCharacter->GetCurrentStanceGameplayTag().ToString(),
		                                  *PlayerCharacter->GetDesiredGaitGameplayTag().ToString(),
		                                  *PlayerCharacter->GetDesiredRotationModeGameplayTag().ToString(),
		                                  *PlayerCharacter->GetDesiredStanceGameplayTag().ToString(),
		                                  *CharacterMovementComponentPtr->Velocity.ToString(),
		                                  CharacterMovementComponentPtr->Velocity.Size2D(),
		                                  CharacterMovementComponentPtr->Velocity.Size(),
		                                  *NeonCharacterStateStr,
		                                  *OwnedExplicitTags.ToStringSimple(),
		                                  *BlockedAbilityTags.ToStringSimple()
		);

		UE_LOG(LogLyraCheat, Display, TEXT("%s"), *Message);
	}
	else
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("无法获取CharacterMovementComponent或AbilitySystemComponent"));
	}
}

void ULyraCheatManager::ReportCharacterInfo()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client || LyraPC->GetNetMode() == NM_Standalone)
		{
			if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
			{
				if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
				{
					UE_LOG(LogLyraCheat, Display, TEXT("===== 角色信息上报 ====="));
					UE_LOG(LogLyraCheat, Display, TEXT("玩家名称: %s"), *LyraPS->GetPlayerName());
					UE_LOG(LogLyraCheat, Display, TEXT("英雄ID: %s"), *LyraPS->GetHeroID().ToString());
					
					FVector CharacterLocation = PlayerCharacter->GetActorLocation();
					UE_LOG(LogLyraCheat, Display, TEXT("角色位置: X=%.2f, Y=%.2f, Z=%.2f"),
					       CharacterLocation.X, CharacterLocation.Y, CharacterLocation.Z);
					
					ReportBasicCharacterInfo(PlayerCharacter);
					
					UE_LOG(LogLyraCheat, Display, TEXT("====================="));
				}
			}
		}
	}
}

void ULyraCheatManager::ReportCharacterInfoByTimer(float Interval)
{
	if (UWorld* MyWorld = GetWorld())
	{
		MyWorld->GetTimerManager().SetTimer(ReportCharacterInfoTimerHandle, this, &ULyraCheatManager::ReportCharacterInfo, Interval, true);
	}
}

void ULyraCheatManager::PawnReset()
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* PlayerCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			PlayerCharacter->PawnReset();
		}
	}
}

void ULyraCheatManager::ImproveMonsterLogPriority(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		const UNeonAILogGameSetting* LogCategoryConfig = GetDefault<UNeonAILogGameSetting>();
		if (!LogCategoryConfig)
		{
			return;
		}
		
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("ImproveMonsterLogPriority %s"), bEnable ? TEXT("true") : TEXT("false")));
		}

		FString Priority = "VeryVerbose";
		if (!bEnable)
		{
			Priority = "Log";
		}
		for (auto& Ele : LogCategoryConfig->MonsterLogCategories)
		{
			FString Cmd = "Log " + Ele.ToString() + " " + Priority;
			LyraPC->ConsoleCommand(Cmd);
		}
	}
}

void ULyraCheatManager::SetPlayerOffline(bool bOffline)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			LyraPC->ServerCheat(FString::Printf(TEXT("SetPlayerOffline %s"), bOffline ? TEXT("true") : TEXT("false")));
			return;
		}

		// Standalone or DedicatedServer
		if (ALyraPlayerState* LyraPS = LyraPC->GetPlayerState<ALyraPlayerState>())
		{
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, %s, %lld"), __FUNCTION__, *LyraPS->GetPlayerName(), LyraPS->GetPlayerUID());
			LyraPS->SetOffline(bOffline);
		}
	}
}

void ULyraCheatManager::TogglePassiveSkill(bool bEnable)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("TogglePassiveSkill %s"), bEnable ? TEXT("true") : TEXT("false")));
			return;
		}

		if (auto PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
		{
			UE_LOG(LogLyraCheat, Log, TEXT("%hs, TogglePassiveSkill: %s"), __FUNCTION__, bEnable ? TEXT("true") : TEXT("false"));
			// 开启或关闭被动技能
			PlayerRespawnComp->TogglePassiveSkill(bEnable);
		}
	}
}

#pragma region NPC/Monster Helper Functions

bool ULyraCheatManager::GetBlueprintPathFromCharacterConfig(const FNeonAICharacterConfigTableRow* CharacterConfigRow, const FString& Identifier, FString& OutBlueprintPath)
{
	OutBlueprintPath.Empty();
	
	if (!CharacterConfigRow)
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetBlueprintPathFromCharacterConfig: CharacterConfigRow is null for %s"), *Identifier);
		return false;
	}

	// 检查AIConfigAsset是否有效
	if (CharacterConfigRow->AIConfigAsset.IsNull())
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetBlueprintPathFromCharacterConfig: AIConfigAsset is null for %s"), *Identifier);
		return false;
	}
	
	// 加载AIConfigAsset
	if (const UNeonAIConfigAsset* AIConfigAsset = CharacterConfigRow->AIConfigAsset.LoadSynchronous())
	{
		UClass* CharacterClass = AIConfigAsset->CharacterClass.Get();
		if (CharacterClass)
		{
			// 获取蓝图类的路径
			OutBlueprintPath = CharacterClass->GetPathName();
			
			// 转换为/Game格式的路径
			// 如果路径是/Script/Engine.BlueprintGeneratedClass'/Game/...'格式，提取/Game/...部分
			if (OutBlueprintPath.Contains(TEXT("'")))
			{
				int32 StartIndex = OutBlueprintPath.Find(TEXT("'")) + 1;
				int32 EndIndex = OutBlueprintPath.Find(TEXT("'"), ESearchCase::CaseSensitive, ESearchDir::FromStart, StartIndex);
				if (EndIndex > StartIndex)
				{
					OutBlueprintPath = OutBlueprintPath.Mid(StartIndex, EndIndex - StartIndex);
				}
			}
			
			UE_LOG(LogLyraCheat, Log, TEXT("GetBlueprintPathFromCharacterConfig: Found blueprint path for %s: %s"), *Identifier, *OutBlueprintPath);
			return true;
		}
		else
		{
			UE_LOG(LogLyraCheat, Warning, TEXT("GetBlueprintPathFromCharacterConfig: CharacterClass is null for %s"), *Identifier);
			return false;
		}
	}
	else
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetBlueprintPathFromCharacterConfig: Failed to load AIConfigAsset for %s"), *Identifier);
		return false;
	}
}

bool ULyraCheatManager::GetMonsterBlueprintPathByNPCID(int32 NPCID, FString& OutBlueprintPath)
{
	OutBlueprintPath.Empty();
	
	if (NPCID <= 0)
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetMonsterBlueprintPathByNPCID: Invalid NPCID: %d"), NPCID);
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("GetMonsterBlueprintPathByNPCID: World is null"));
		return false;
	}

	// 获取AIManager
	const UNeonAIManager* AIManager = UNeonAIManager::Get(World);
	if (!AIManager)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("GetMonsterBlueprintPathByNPCID: AIManager is null"));
		return false;
	}

	// 获取AISettings
	const UNeonAISettings* AISettings = UNeonAISettings::GetPtr();
	if (!AISettings)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("GetMonsterBlueprintPathByNPCID: AISettings is null"));
		return false;
	}

	// 通过GameplayTagManager获取所有已注册的Tag
	UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
	FGameplayTagContainer AllTagsContainer;
	TagManager.RequestAllGameplayTags(AllTagsContainer, false);
	TArray<FGameplayTag> AllTags = AllTagsContainer.GetGameplayTagArray();
	
	// 遍历所有Tag，查找匹配ID的CharacterConfig
	for (const FGameplayTag& Tag : AllTags)
	{
		// 尝试获取CharacterConfig
		if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(Tag))
		{
			// 检查ID是否匹配
			if (CharacterConfigRow->ID == NPCID)
			{
				FString Identifier = FString::Printf(TEXT("NPCID %d"), NPCID);
				if (GetBlueprintPathFromCharacterConfig(CharacterConfigRow, Identifier, OutBlueprintPath))
				{
					return true;
				}
			}
		}
	}
	
	UE_LOG(LogLyraCheat, Warning, TEXT("GetMonsterBlueprintPathByNPCID: No matching CharacterConfig found for NPCID: %d"), NPCID);
	return false;
}

bool ULyraCheatManager::GetMonsterBlueprintPathByTag(const FString& TagString, FString& OutBlueprintPath)
{
	OutBlueprintPath.Empty();
	
	if (TagString.IsEmpty())
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetMonsterBlueprintPathByTag: TagString is empty"));
		return false;
	}

	// 将字符串转换为FGameplayTag
	FGameplayTag AssetTag = UGameplayTagsManager::Get().RequestGameplayTag(FName(*TagString), false);
	if (!AssetTag.IsValid())
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("GetMonsterBlueprintPathByTag: Failed to convert TagString to GameplayTag: %s"), *TagString);
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("GetMonsterBlueprintPathByTag: World is null"));
		return false;
	}

	// 获取AIManager
	const UNeonAIManager* AIManager = UNeonAIManager::Get(World);
	if (!AIManager)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("GetMonsterBlueprintPathByTag: AIManager is null"));
		return false;
	}
	// 直接通过Tag获取CharacterConfig
	if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(AssetTag))
	{
		FString Identifier = FString::Printf(TEXT("Tag %s"), *TagString);
		return GetBlueprintPathFromCharacterConfig(CharacterConfigRow, Identifier, OutBlueprintPath);
	}
	
	UE_LOG(LogLyraCheat, Warning, TEXT("GetMonsterBlueprintPathByTag: No matching CharacterConfig found for Tag: %s"), *TagString);
	return false;

}

void ULyraCheatManager::TeleportToNavigableLocation(double X, double Y, double Z, float Extent, bool RandomLocation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("TeleportToNavigableLocation: World is null"));
		return;
	}
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("TeleportToNavigableLocation %.2f %.2f %.2f %.2f %d"), X, Y, Z, Extent, RandomLocation));
			return;
		}

		FNavLocation NavLocation;
		bool bSuccess = false;
		FVector Loc = FVector::ZeroVector;
		if (ALyraCharacter* LyraCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			for (int i = 1; i < 4; ++i)
			{
				bool Found = false;
				UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
				for (size_t j = 0; j < 5; j++)
				{
					if (RandomLocation)
					{
						bSuccess = NavSystem->GetRandomPointInNavigableRadius(FVector(X, Y, Z), Extent * i * i, NavLocation);
					}
					else
					{
						FVector ExtentVector(Extent * i * i);
						const FNavAgentProperties& NavAgentProperties = LyraCharacter->GetNavAgentPropertiesRef();
						bSuccess = NavSystem->ProjectPointToNavigation(FVector(X, Y, Z), NavLocation, ExtentVector, &NavAgentProperties);
					}
#if WITH_EDITOR
					DrawDebugSphere(GetWorld(), NavLocation.Location, 50.f, 15, FColor::Red, false, 10.0f);
#endif
					if (UCapsuleComponent* CapsuleComp = LyraCharacter->GetCapsuleComponent())
					{
						float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
						Loc = NavLocation.Location + FVector(0, 0, CapsuleHalfHeight + 20);
						if (bSuccess && World->FindTeleportSpot(LyraCharacter, Loc, FRotator()))
						{
							Found = true;
							break;
						}
					}

				}
				if (Found) break;
			}
			// Teleport the player
			if (bSuccess)
			{
				StreamingAndTeleportCharacter(Loc);
			}
		}
	}
}

void ULyraCheatManager::StreamingAndTeleportCharacter(FVector Loc)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Owner = LyraPC;
		if (AWPStreamingSourceActor* StreamingSourceActor = GetWorld()->SpawnActor<AWPStreamingSourceActor>(Loc, FRotator(), SpawnInfo))
		{
			StreamingSourceActor->OnWPStreamingComplete.AddDynamic(this, &ULyraCheatManager::TeleportToLocation);
		}
	}
}

void ULyraCheatManager::TeleportToLocation(const FVector& Location)
{
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (ALyraCharacter* LyraCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			if(!LyraCharacter->TeleportTo(Location, LyraCharacter->GetActorRotation()))
			{
				LyraCharacter->SetActorLocation(Location );
			}
#if WITH_EDITOR
			DrawDebugBox(GetWorld(), Location, FVector(100), FColor::Green, false, 10.0f, 0, 10.0f);
#endif
		}
	}
}

void ULyraCheatManager::DrawRespawnLocationDebugSphere(float SphereRadius)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("DrawRespawnLocationDebugSphere: World is null"));
		return;
	}
	
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(GetOuterAPlayerController()))
	{
		if (LyraPC->GetNetMode() == NM_Client)
		{
			// Automatically send cheat to server for convenience.
			LyraPC->ServerCheat(FString::Printf(TEXT("DrawRespawnLocationDebugSphere %.2f"), SphereRadius));
			return;
		}
		//调用Gamemode的GetRespawnPoint方法
		if (ALyraGameMode* GameMode = Cast<ALyraGameMode>(World->GetAuthGameMode()))
		{
			FTransform RespawnTrans;
			GameMode->GetRespawnPoint(LyraPC, LyraPC->GetPawn(), RespawnTrans);
		}
	}
}


AActor* ULyraCheatManager::SpawnActorWithCollisionHandling(UClass* ActorClass, const FVector& SpawnLocation, const FRotator& SpawnRotation, ESpawnActorCollisionHandlingMethod CollisionHandlingMethod)
{
	if (!ActorClass)
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("SpawnActorWithCollisionHandling: ActorClass is null"));
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogLyraCheat, Error, TEXT("SpawnActorWithCollisionHandling: World is null"));
		return nullptr;
	}

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.SpawnCollisionHandlingOverride = CollisionHandlingMethod;

	AActor* SpawnedActor = World->SpawnActor<AActor>(ActorClass, SpawnLocation, SpawnRotation, SpawnInfo);
	
	if (SpawnedActor)
	{
		UE_LOG(LogLyraCheat, Log, TEXT("SpawnActorWithCollisionHandling: Successfully spawned %s at %s (CollisionHandling: %d)"), 
			*GetNameSafe(SpawnedActor), *SpawnLocation.ToString(), (int32)CollisionHandlingMethod);
	}
	else
	{
		UE_LOG(LogLyraCheat, Warning, TEXT("SpawnActorWithCollisionHandling: Failed to spawn %s at %s (CollisionHandling: %d)"), 
			*GetNameSafe(ActorClass), *SpawnLocation.ToString(), (int32)CollisionHandlingMethod);
	}

	return SpawnedActor;
}

#if WITH_EDITOR
void ULyraCheatManager::GetMonsterIDAndTagByBlueprintPath(const FString& BlueprintPath)
{
	if (BlueprintPath.IsEmpty())
	{
		FString ErrorMsg = TEXT("GetMonsterIDAndTagByBlueprintPath: BlueprintPath is empty");
		UE_LOG(LogLyraCheat, Warning, TEXT("%s"), *ErrorMsg);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, ErrorMsg);
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		FString ErrorMsg = TEXT("GetMonsterIDAndTagByBlueprintPath: World is null");
		UE_LOG(LogLyraCheat, Error, TEXT("%s"), *ErrorMsg);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, ErrorMsg);
		}
		return;
	}

	// 获取AIManager
	const UNeonAIManager* AIManager = UNeonAIManager::Get(World);
	if (!AIManager)
	{
		FString ErrorMsg = TEXT("GetMonsterIDAndTagByBlueprintPath: AIManager is null");
		UE_LOG(LogLyraCheat, Error, TEXT("%s"), *ErrorMsg);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, ErrorMsg);
		}
		return;
	}

	// 规范化蓝图路径（移除末尾的_C后缀，如果存在）
	// 例如：/Game/Path/BP.BP_C -> /Game/Path/BP.BP
	auto NormalizeBlueprintPath = [](const FString& Path) -> FString
	{
		FString Normalized = Path;
		// 查找最后一个点号的位置
		int32 LastDotIndex = Normalized.Find(TEXT("."), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		if (LastDotIndex != INDEX_NONE)
		{
			// 检查点号后是否以_C结尾
			FString AfterDot = Normalized.Mid(LastDotIndex + 1);
			if (AfterDot.EndsWith(TEXT("_C")))
			{
				// 移除_C后缀
				Normalized = Normalized.Left(LastDotIndex + 1) + AfterDot.LeftChop(2);
			}
		}
		return Normalized;
	};

	FString NormalizedPath = NormalizeBlueprintPath(BlueprintPath);

	// 通过GameplayTagManager获取所有已注册的Tag
	UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
	FGameplayTagContainer AllTagsContainer;
	TagManager.RequestAllGameplayTags(AllTagsContainer, false);
	TArray<FGameplayTag> AllTags = AllTagsContainer.GetGameplayTagArray();
	
	// 遍历所有Tag，查找匹配蓝图路径的CharacterConfig
	for (const FGameplayTag& Tag : AllTags)
	{
		// 尝试获取CharacterConfig
		if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(Tag))
		{
			// 获取蓝图路径
			FString ConfigBlueprintPath;
			if (GetBlueprintPathFromCharacterConfig(CharacterConfigRow, Tag.ToString(), ConfigBlueprintPath))
			{
				// 规范化配置的蓝图路径
				FString NormalizedConfigPath = NormalizeBlueprintPath(ConfigBlueprintPath);

				// 比较规范化后的路径（精确匹配）
				if (NormalizedConfigPath == NormalizedPath)
				{
					int32 NPCID = CharacterConfigRow->ID;
					FString TagString = Tag.ToString();
					
					// 输出到日志
					UE_LOG(LogLyraCheat, Log, TEXT("GetMonsterIDAndTagByBlueprintPath: Found ID=%d, Tag=%s for BlueprintPath=%s"), 
						NPCID, *TagString, *BlueprintPath);
					
					// 输出到屏幕
					if (GEngine)
					{
						FString SuccessMsg = FString::Printf(TEXT("Monster Info - Blueprint: %s\nID: %d\nTag: %s"), 
							*BlueprintPath, NPCID, *TagString);
						GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Green, SuccessMsg);
					}
					return;
				}
			}
		}
	}
	
	// 未找到匹配项
	FString ErrorMsg = FString::Printf(TEXT("GetMonsterIDAndTagByBlueprintPath: No matching CharacterConfig found for BlueprintPath: %s"), *BlueprintPath);
	UE_LOG(LogLyraCheat, Warning, TEXT("%s"), *ErrorMsg);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, ErrorMsg);
	}
}
#endif

#pragma endregion