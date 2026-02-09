// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraPlayerState.h"

#include "AbilitySystem/Attributes/LyraCombatSet.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "Character/LyraPawnData.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Engine/World.h"
#include "GameModes/LyraExperienceManagerComponent.h"
//@TODO: Would like to isolate this a bit better to get the pawn data in here without this having to know about other stuff
#include "GameModes/LyraGameMode.h"
#include "GameModes/LyraGameState.h"
#include "LyraLogChannels.h"
#include "LyraPlayerController.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Lasting.h"
#include "Messages/LyraVerbMessage.h"
#include "Net/UnrealNetwork.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment_Damage.h"
#include "Equipment/Projectile/Subsystem/NeonProjectileSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Equipment/Projectile/Data/ProjectileHitInfoData.h"
#include "Engine/GameInstance.h"
#include "NeonSystems/NeonInteractDevice/NeonInteractDeviceSubsystem.h"
#include "ScriptSystem/GameAudioSubsystem.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraPlayerState)

class AController;
class APlayerState;
class FLifetimeProperty;

const FName ALyraPlayerState::NAME_LyraAbilityReady("LyraAbilitiesReady");

int64 ALyraPlayerState::PlayerUIDCounter = 0;

ALyraPlayerState::ALyraPlayerState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, MyPlayerConnectionType(ELyraPlayerConnectionType::Player)
{
	// AbilitySystemComponent needs to be updated at a high frequency.
	SetNetUpdateFrequency(100.0f);

	MyTeamID = FGenericTeamId::NoTeam;
	MySquadID = INDEX_NONE;
	PrimaryActorTick.bCanEverTick = true;
}


void ALyraPlayerState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	
}

void ALyraPlayerState::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ALyraPlayerState::Reset()
{
	Super::Reset();
}

void ALyraPlayerState::ClientInitialize(AController* C)
{
	Super::ClientInitialize(C);

	if (ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(GetPawn()))
	{
		PawnExtComp->CheckDefaultInitialization();
	}
}

void ALyraPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);

	//@TODO: Copy stats
}

void ALyraPlayerState::OnDeactivated()
{
	bool bDestroyDeactivatedPlayerState = false;

	switch (GetPlayerConnectionType())
	{
		case ELyraPlayerConnectionType::Player:
		case ELyraPlayerConnectionType::InactivePlayer:
			//@TODO: Ask the experience if we should destroy disconnecting players immediately or leave them around
			// (e.g., for long running servers where they might build up if lots of players cycle through)
			bDestroyDeactivatedPlayerState = true;
			break;
		default:
			bDestroyDeactivatedPlayerState = true;
			break;
	}
	
	SetPlayerConnectionType(ELyraPlayerConnectionType::InactivePlayer);

	if (bDestroyDeactivatedPlayerState)
	{
		Destroy();
	}
}

void ALyraPlayerState::OnReactivated()
{
	if (GetPlayerConnectionType() == ELyraPlayerConnectionType::InactivePlayer)
	{
		SetPlayerConnectionType(ELyraPlayerConnectionType::Player);
	}
}

void ALyraPlayerState::OnExperienceLoaded(const ULyraExperienceDefinition* /*CurrentExperience*/)
{
	if (ALyraGameMode* LyraGameMode = GetWorld()->GetAuthGameMode<ALyraGameMode>())
	{
		if (const ULyraPawnData* NewPawnData = LyraGameMode->GetPawnDataForController(GetOwningController()))
		{
			SetPawnData(NewPawnData);
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("ALyraPlayerState::OnExperienceLoaded(): Unable to find PawnData to initialize player state [%s]!"), *GetNameSafe(this));
		}
	}
}

void ALyraPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PawnData, SharedParams);
	SharedParams.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bHoldSprint, SharedParams);

	SharedParams.RepNotifyCondition = REPNOTIFY_Always;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ChooseHeroID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ConfirmHeroID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RealHeroID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bQuitMatchOnServer, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bOffline, SharedParams);
	
	SharedParams.Condition = COND_None;
	SharedParams.RepNotifyCondition = REPNOTIFY_OnChanged;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MyPlayerConnectionType, SharedParams)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MyTeamID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MySquadID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PlayerUID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, HeroID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsMale, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PlayerNameColor, SharedParams);

	SharedParams.Condition = ELifetimeCondition::COND_SkipOwner;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedViewRotation, SharedParams);

	DOREPLIFETIME(ThisClass, StatTags);	
}

FRotator ALyraPlayerState::GetReplicatedViewRotation() const
{
	// Could replace this with custom replication
	return ReplicatedViewRotation;
}

void ALyraPlayerState::SetReplicatedViewRotation(const FRotator& NewRotation)
{
	if (NewRotation != ReplicatedViewRotation)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedViewRotation, this);
		ReplicatedViewRotation = NewRotation;
	}
}

ALyraPlayerController* ALyraPlayerState::GetLyraPlayerController() const
{
	return Cast<ALyraPlayerController>(GetOwner());
}

UAbilitySystemComponent* ALyraPlayerState::GetAbilitySystemComponent() const
{
	return GetLyraAbilitySystemComponent();
}

void ALyraPlayerState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void ALyraPlayerState::BeginPlay()
{
	Super::BeginPlay();
	if (GetLocalRole() == ROLE_Authority)
	{
		PlayerUID = ++ALyraPlayerState::PlayerUIDCounter;
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraPlayerState::BeginPlay  InitCountWholeGame PlayerUID = %lld"), PlayerUID);
		InitCountWholeGame();
	}
	if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
	{
		if (!DamageManagerSubsystem->OnDamageKilled.IsAlreadyBound(this, &ThisClass::OnDamageKilled))
		{
			DamageManagerSubsystem->OnDamageKilled.AddDynamic(this, &ThisClass::OnDamageKilled);
		}

		if (!DamageManagerSubsystem->OnDamageApplied.IsAlreadyBound(this, &ThisClass::OnDamageAppliedEvent))
		{
			DamageManagerSubsystem->OnDamageApplied.AddDynamic(this, &ThisClass::OnDamageAppliedEvent);
		}

	}

	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		//监听重生完成事件，此时一定有PlayerState
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		RespawnCompleteEventHandle = MessageSubsystem.RegisterListener(GlobalTags->EventTag_Respawn_Complete, this, &ThisClass::OnPlayerRespawnComplete);
		PlayerOndeathstartedHandle = MessageSubsystem.RegisterListener(GlobalTags->EventTag_Player_OnDeathStarted, this, &ThisClass::OnPlayerOndeathstarted);
	}
}

void ALyraPlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{	
	//unbind Events
	if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
	{
		if (DamageManagerSubsystem->OnDamageKilled.IsAlreadyBound(this, &ThisClass::OnDamageKilled))
		{
			DamageManagerSubsystem->OnDamageKilled.RemoveDynamic(this, &ThisClass::OnDamageKilled);
		}

		if (!DamageManagerSubsystem->OnDamageApplied.IsAlreadyBound(this, &ThisClass::OnDamageAppliedEvent))
		{
			DamageManagerSubsystem->OnDamageApplied.RemoveDynamic(this, &ThisClass::OnDamageAppliedEvent);
		}
	}

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(RespawnCompleteEventHandle);
	MessageSubsystem.UnregisterListener(PlayerOndeathstartedHandle);
	Super::EndPlay(EndPlayReason);
}


void ALyraPlayerState::SetPawnData(const ULyraPawnData* InPawnData)
{
	check(InPawnData);

	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	if (PawnData)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("Trying to set PawnData [%s] on player state [%s] that already has valid PawnData [%s]."), *GetNameSafe(InPawnData), *GetNameSafe(this), *GetNameSafe(PawnData));
		return;
	}

	// 当角色ID未设置时, 从PawnData获取该值并设置. 死亡重生时该值将保留
	if (HeroID.IsNone())
	{
		SetHeroID(FName(FString::FromInt(PawnData->DefaultHeroID)));
	}

	ForceNetUpdate();
}

void ALyraPlayerState::OnRep_PawnData()
{
}

void ALyraPlayerState::SetPlayerUID(int64 UID)
{
	if (PlayerUID > 0)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraPlayerState::SetPlayerUID  OldPlayerUID = %lld, NewPlayerUID = %lld"), PlayerUID, UID);
		ResetCountWholeGame(PlayerUID, UID);
	}
	PlayerUID = UID;
}

bool ALyraPlayerState::ValidateHitInfo(const FProjectileHitInfoData& HitInfo) const
{
	return true;
}

void ALyraPlayerState::SendHitInfoToServer(const FProjectileHitInfoData& HitInfo)
{
	if (HasAuthority())
	{
		ProcessHitInfo(HitInfo);
	}
	else
	{
		ServerProcessProjectileHit(HitInfo);
	}
}

void ALyraPlayerState::ProcessHitInfo(const FProjectileHitInfoData& HitInfo)
{
	ANeonProjectileBase* Projectile = nullptr;
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	if (ProjectileSystem != nullptr)
	{
		Projectile = ProjectileSystem->FindByGuid(HitInfo.ProjectileID);
	}
	if (!Projectile) return;
	
	if (auto DamageFragment = Projectile->FindProjectileFragmentByClass<UProjectileFragment_Damage>())
	{
		if (HasAuthority())
		{
			DamageFragment->ApplyDamageFromHitInfo(HitInfo, Projectile);
		}
	}
}

void ALyraPlayerState::ServerProcessProjectileHit_Implementation(const FProjectileHitInfoData& HitInfo)
{
	if (ValidateHitInfo(HitInfo))
	{
		ProcessHitInfo(HitInfo);
	}
}

void ALyraPlayerState::SendExplosionInfoToServer(const FProjectileExplosionInfoData& ExplosionInfo)
{
	if (HasAuthority())
	{
		ProcessExplosionInfo(ExplosionInfo);
	}
	else
	{
		ServerProcessExplosionInfo(ExplosionInfo);
	}
}

void ALyraPlayerState::ProcessExplosionInfo(const FProjectileExplosionInfoData& ExplosionInfo)
{
	ANeonProjectileBase* Projectile = nullptr;
	UNeonProjectileSubsystem* ProjectileSystem = GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	if (ProjectileSystem != nullptr)
	{
		Projectile = ProjectileSystem->FindByGuid(ExplosionInfo.ProjectileID);
	}
	if (!Projectile) return;
	
	if (auto DamageFragment = Projectile->FindProjectileFragmentByClass<UProjectileFragment_Damage>())
	{
		if (HasAuthority())
		{
			DamageFragment->ApplyDamageFromExplosionInfo(ExplosionInfo, Projectile);
		}
	}
}

void ALyraPlayerState::ServerProcessExplosionInfo_Implementation(const FProjectileExplosionInfoData& ExplosionInfo)
{
	ProcessExplosionInfo(ExplosionInfo);
}

void ALyraPlayerState::SetHoldSprint_Implementation(bool bNewHoldSprint)
{
	bHoldSprint = bNewHoldSprint;

	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bHoldSprint, this);

	ALyraPlayerController* LyraPlayerController = GetLyraPlayerController();
	if (nullptr == LyraPlayerController)
	{
		return;
	}
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPlayerController->GetCharacter());
	if (nullptr == LyraCharacter)
	{
		return;
	}
	LyraCharacter->bHoldSprint = bHoldSprint;
}

void ALyraPlayerState::SetPlayerConnectionType(ELyraPlayerConnectionType NewType)
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MyPlayerConnectionType, this);
	MyPlayerConnectionType = NewType;
}

void ALyraPlayerState::SetSquadID(int32 NewSquadId)
{
	if (HasAuthority())
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MySquadID, this);

		MySquadID = NewSquadId;
	}
}

void ALyraPlayerState::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	if (HasAuthority())
	{
		const FGenericTeamId OldTeamID = MyTeamID;

		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MyTeamID, this);
		MyTeamID = NewTeamID;
		ConditionalBroadcastTeamChanged(this, OldTeamID, NewTeamID);
	}
	else
	{
		NEON_UE_LOG(this, LogLyraTeams, Error, TEXT("Cannot set team for %s on non-authority"), *GetPathName(this));
	}
}

FGenericTeamId ALyraPlayerState::GetGenericTeamId() const
{
	return MyTeamID;
}

void ALyraPlayerState::SetHeroID(FName InHeroID)
{
	if (HasAuthority())
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, HeroID, this);
		HeroID = InHeroID;
	}
}

FName ALyraPlayerState::GetHeroID()
{ 
	return HeroID; 
}

void ALyraPlayerState::SetSex(bool bismale)
{
	bIsMale = bismale;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsMale, this);
}

bool ALyraPlayerState::GetSexIsMale()
{
	return bIsMale;
}

void ALyraPlayerState::SetQuitMatchOnServer(bool b)
{
	bQuitMatchOnServer = b;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bQuitMatchOnServer, this);
}

bool ALyraPlayerState::IsQuitMatchOnServer()
{
	return bQuitMatchOnServer;
}

void ALyraPlayerState::SetOffline(bool b)
{
	bOffline = b;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bOffline, this);
	
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->SetCountWholeGamePlayerOffline(GetPlayerUID(), bOffline);
	UNeonInteractDeviceSubsystem::Get(this)->OnPlayerOfflineChange(GetPlayerUID(), bOffline);
	
	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Player_Offline;
		Message.Instigator = GetPawn<ALyraCharacter>();
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
		GameState->MulticastReliableMessageToClients(Message);
		
	}
}

bool ALyraPlayerState::IsOffline()
{
	return bOffline;
}

//个人撤离结果
void ALyraPlayerState::SetEvacuation(bool bEvacuation)
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->SetCountWholeGamePlayerEvacuationResult(GetPlayerUID(), bEvacuation);
}

void ALyraPlayerState::SetReLoginCount(int Count)
{
	ReLoginCount = Count;
}

int ALyraPlayerState::GetReLoginCount()
{
	return ReLoginCount;
}

void ALyraPlayerState::SetFirstLoginTime(double t)
{
	FirstLoginTime = t;
}

double ALyraPlayerState::GetFirstLoginTime()
{
	return FirstLoginTime;
}

void ALyraPlayerState::SetFullyQuitedMatch(bool b)
{
	bFullyQuitedMatch = b;
}

bool ALyraPlayerState::IsFullyQuitedMatch()
{
	return bFullyQuitedMatch;
}

FOnLyraTeamIndexChangedDelegate* ALyraPlayerState::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void ALyraPlayerState::SetPlayerName(const FString& S)
{	
	Super::SetPlayerName(S);
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->SetCountWholeGamePlayerName(GetPlayerUID(), GetPlayerName());
}

void ALyraPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();
	//ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	//if (!IsValid(GameState))  return;
	//GameState->SetCountWholeGamePlayerName(GetPlayerUID(), GetPlayerName());
}

void ALyraPlayerState::InitCountWholeGame()
{
	if (IsABot())
	{
		return;
	}
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraPlayerState::InitCountWholeGame Begin PlayerUID = %lld"), GetPlayerUID());
	if (GetReLoginCount() > 0)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraPlayerState::InitCountWholeGame  PlayerUID = %lld, ReLoginCount = %d"), GetPlayerUID(), GetReLoginCount());
		return;
	}
	if (GetNetMode() == NM_Client)
	{
		return;
	}
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->SetPlayerWholeGameCountData(GetPlayerUID());
}

void ALyraPlayerState::ResetCountWholeGame(int64 OldPlayUID, int64 NewPlayerUID)
{
	if (GetNetMode() == NM_Client)
	{
		return;
	}
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->ReSetPlayerWholeGameCountData(OldPlayUID, NewPlayerUID);
}

void ALyraPlayerState::OnDamageKilled(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult)
{
	if (!IsValid(GetLyraPlayerController()))
	{
		return;
	}

	if (DamageContext.Instigator!=GetPawn() && DamageContext.DamageCauser!=GetPawn() && DamageContext.DamageCauser!=this)
	{
		return;
	}
	
	if (Target->IsA<ANeonAICharacter>())
	{
		ANeonAICharacter* TargetAICharacter = Cast<ANeonAICharacter>(Target);
		if (TargetAICharacter->GetRoleType() != ERoleType::Monster) return;
		ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
		if (!IsValid(GameState))  return;
		GameState->CountWholeGameKills(GetPlayerUID(), 1);
	}
}

void ALyraPlayerState::OnDamageAppliedEvent(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult)
{
	if (!IsValid(GetLyraPlayerController()))
	{
		return;
	}
		
	if (DamageContext.Instigator!=GetPawn() && DamageContext.DamageCauser!=GetPawn() && DamageContext.DamageCauser!=this)
	{
		return;
	}

	if (Target->IsA<ANeonAICharacter>())
	{
		ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
		if (!IsValid(GameState))  return;
		GameState->CountWholeGameDamage(GetPlayerUID(), DamageResult.ActualDamage);
	}
}

void ALyraPlayerState::CountWholeGameHealing(float value)
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->CountWholeGameHealing(GetPlayerUID(), value);
}

void ALyraPlayerState::CountWholeGameKills(int32 value)
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->CountWholeGameKills(GetPlayerUID(), value);
}

void ALyraPlayerState::CountDeath(int32 value)
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->CountDeath(GetPlayerUID(), value);
}

void ALyraPlayerState::CountWholeGameGetValue(int32 Value)
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->CountWholeGameGetValue(GetPlayerUID(), Value);
}

void ALyraPlayerState::OnRep_PlayerNameColor()
{
	//ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	//if (!IsValid(GameState))  return;
	//GameState->SetCountWholeGamePlayerColor(GetPlayerUID(), PlayerNameColor);
}

void ALyraPlayerState::SetPlayerNameColor(const FLinearColor& Color)
{
	PlayerNameColor = Color;
	ALyraPlayerController* LyraPC = GetLyraPlayerController();
	if (LyraPC)
	{
		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPC->GetCharacter());
		if (IsValid(LyraCharacter))
		{
			LyraCharacter->OnSetPlayerColor.Broadcast(LyraCharacter, PlayerNameColor);
		}
	}
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;
	GameState->SetCountWholeGamePlayerColor(GetPlayerUID(), PlayerNameColor);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerNameColor, this);
}

void ALyraPlayerState::OnRep_MyTeamID(FGenericTeamId OldTeamID)
{
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}

void ALyraPlayerState::OnRep_MySquadID()
{
	//@TODO: Let the squad subsystem know (once that exists)
}



void ALyraPlayerState::AddStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.AddStack(Tag, StackCount);
}

void ALyraPlayerState::RemoveStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.RemoveStack(Tag, StackCount);
}

int32 ALyraPlayerState::GetStatTagStackCount(FGameplayTag Tag) const
{
	return StatTags.GetStackCount(Tag);
}

bool ALyraPlayerState::HasStatTag(FGameplayTag Tag) const
{
	return StatTags.ContainsTag(Tag);
}

void ALyraPlayerState::ClientBroadcastMessage_Implementation(const FLyraVerbMessage Message)
{
	// This check is needed to prevent running the action when in standalone mode
	if (GetNetMode() == NM_Client)
	{
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
	}
}

bool ALyraPlayerState::IsFirstSpawn()
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))
	{
		return true;
	}
	FWholeGameCountData WholeGameCountData = GameState->GetPlayerCountData(GetPlayerUID());
	if (WholeGameCountData.DeathCount == 0 && GetReLoginCount() == 0 )
	{
		return true;
	}
	return false;
}

bool ALyraPlayerState::IsDeathOrDying()
{
	ALyraPlayerController* LyraPC = GetLyraPlayerController();
	if (!LyraPC)
	{
		return false;
	}
	

	if (!LyraPC->GetPawn())
	{
		return true;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPC->GetCharacter());
	if (!LyraCharacter)
	{
		return false;
	}
	
	ULyraHealthComponent* HPComp = LyraCharacter->GetHealthComponent();
	if (!HPComp)
	{
		return false;
	}

	return HPComp->IsDeadOrDying();
}

bool ALyraPlayerState::IsLocallyControlled() const
{
	if (APawn* Pawn = GetPawn())
	{
		return Pawn->IsLocallyControlled(); 
	}

	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		return PC->IsLocalController();
	}

	return false;
}

void ALyraPlayerState::ClientPlaySoundAudio_Implementation(AActor* TriggerActor, int32 EventId)
{
	if (UGameAudioSubsystem* const audioSubsystem = GetGameInstance()->GetSubsystem<UGameAudioSubsystem>())
	{
		if (TriggerActor != nullptr)
		{
			if (ALyraPlayerState* const TriggerPlayerState = Cast<ALyraPlayerState>(TriggerActor))
			{
				APawn* audioActor = TriggerPlayerState ? TriggerPlayerState->GetPawn() : GetPawn();
				audioSubsystem->PostEvent(EventId, audioActor);
			}
			else
			{
				audioSubsystem->PostEvent(EventId, TriggerActor);
			}
		}
		else
		{
			APawn* const audioActor = GetPawn();
			audioSubsystem->PostEvent(EventId, audioActor);
		}
	}
}

#pragma region Hero
void ALyraPlayerState::SetChooseHeroID(int32 InChooseHeroID, bool bNeedQueryHeroSkin)
{
	// TODO
	/*
	ALyraPlayerController* PC = GetPlayerController<ALyraPlayerController>();
	if (PC && !PC->IsGamePlayer())
	{
		UE_LOG(LogPlayer, Log, TEXT("ALyraPlayerState SetChooseHeroID is an ob player"));
		return;
	}
	*/
	ChooseHeroID = InChooseHeroID;
	MARK_PROPERTY_DIRTY_FROM_NAME(ALyraPlayerState, ChooseHeroID, this);
	ForceNetUpdate();

}

void ALyraPlayerState::SetConfirmHeroID(int32 InConfirmHeroID, bool bNeedQueryHeroSkin)
{
	ConfirmHeroID = InConfirmHeroID;
	MARK_PROPERTY_DIRTY_FROM_NAME(ALyraPlayerState, ConfirmHeroID, this);

	RealHeroID = ConfirmHeroID;
	MARK_PROPERTY_DIRTY_FROM_NAME(ALyraPlayerState, RealHeroID, this);
	ForceNetUpdate();
}

void ALyraPlayerState::InitHeroInfo()
{

}

void ALyraPlayerState::OnRep_ChooseHeroID()
{

}

void ALyraPlayerState::OnRep_ConfirmHeroID()
{

}

void ALyraPlayerState::OnRep_RealHeroID()
{

}
#pragma endregion

#pragma region 死亡判断
void ALyraPlayerState::OnPlayerRespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Message)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Message.Instigator);
	if (!IsValid(LyraCharacter)) return;
	ALyraPlayerState* LPS = LyraCharacter->GetLyraPlayerState();
	if (!IsValid(LPS)) return;
	if (LPS->GetPlayerUID() != GetPlayerUID()) return;

	bDeath = false;
}
void ALyraPlayerState::OnPlayerOndeathstarted(FGameplayTag Channel, const FLyraVerbMessage& Message)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Message.Instigator);
	if (!IsValid(LyraCharacter)) return;
	ALyraPlayerState* LPS = LyraCharacter->GetLyraPlayerState();
	if (!IsValid(LPS)) return;
	if (LPS->GetPlayerUID() != GetPlayerUID()) return;

	bDeath = true;
}
#pragma endregion

#pragma region 玩家技能冷却/充能数据以及持续性技能数据
void ALyraPlayerState::SaveHeroSkillData(AActor* OwningActor)
{
	SaveHeroSkillCooldownAndChargeData(OwningActor);
	SnapshotActiveLastingAbilityTags(OwningActor);
	RegisterEndListenersForSavedAbilities();
}

void ALyraPlayerState::SaveHeroSkillCooldownAndChargeData(AActor* OwningActor)
{
	// 清除之前的技能冷却以及充能数据
	HeroSkillCooldownAndChargeDatas.Empty();
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(OwningActor);
	if (!IsValid(LyraCharacter)) return;

	ULyraAbilitySystemComponent* ASC = LyraCharacter->GetLyraAbilitySystemComponent();
	if (!IsValid(ASC)) return;

	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (!NeonGameplayGlobalGameSetting) return;
	
	// 遍历所有GE
	const FActiveGameplayEffectsContainer& ActiveGameplayEffectsContainer = ASC->GetActiveGameplayEffects();
	for (const FActiveGameplayEffect& ActiveGameplayEffect : &ActiveGameplayEffectsContainer)
	{
		if (ActiveGameplayEffect.Spec.GetDynamicAssetTags().IsEmpty()) continue;
		FGameplayTag AbilityTag = ActiveGameplayEffect.Spec.GetDynamicAssetTags().First();
		if (!AbilityTag.IsValid()) continue;

		// 获取GE的AssetTags
		FGameplayTagContainer AssetTagContainer;
		ActiveGameplayEffect.Spec.GetAllAssetTags(AssetTagContainer);

		FGameplayTagContainer CooldownTagContainer;
		CooldownTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Cooldown);
		CooldownTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_PersistOnDeath);

		FGameplayTagContainer ChargeTagContainer;
		ChargeTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Charge);
		ChargeTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_PersistOnDeath);

		FGameplayTagContainer RechargeTagContainer;
		RechargeTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Recharge);
		RechargeTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_PersistOnDeath);

		// 存储冷却数据
		if (AssetTagContainer.HasAll(CooldownTagContainer))
		{
			FNeonHeroSkillCooldownAndChargeData CooldownData;
			CooldownData.bIsCooldownData = true;
			CooldownData.bIsChargeData = false;
			CooldownData.CooldownDuration = ActiveGameplayEffect.GetDuration();
			CooldownData.StartServerWorldTimeStamp = ActiveGameplayEffect.StartServerWorldTime;
			CooldownData.AbilityTag = AbilityTag;
			CooldownData.Priority = 0;
			HeroSkillCooldownAndChargeDatas.AddUnique(CooldownData);
		}

		// 存储充能数据
		if (AssetTagContainer.HasAll(ChargeTagContainer))
		{
			FNeonHeroSkillCooldownAndChargeData ChargeData;
			ChargeData.bIsChargeData = true;
			ChargeData.bIsCooldownData = false;
			ChargeData.ChargeStackCount = ActiveGameplayEffect.Spec.GetStackCount();
			ChargeData.AbilityTag = AbilityTag;
			ChargeData.Priority = 0;
			HeroSkillCooldownAndChargeDatas.AddUnique(ChargeData);
		}

		// 存储充能恢复数据
		if (AssetTagContainer.HasAll(RechargeTagContainer))
		{
			FNeonHeroSkillCooldownAndChargeData RechargeData;
			RechargeData.bIsCooldownData = true;
			RechargeData.bIsChargeData = true;
			RechargeData.StartServerWorldTimeStamp = ActiveGameplayEffect.StartServerWorldTime;
			RechargeData.AbilityTag = AbilityTag;
			RechargeData.Priority = 1;
			HeroSkillCooldownAndChargeDatas.AddUnique(RechargeData);
		}
	}
}

void ALyraPlayerState::SnapshotActiveLastingAbilityTags(AActor* OwningActor)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(OwningActor);
	if (!IsValid(LyraCharacter)) return;

	ULyraAbilitySystemComponent* ASC = LyraCharacter->GetLyraAbilitySystemComponent();
	if (!IsValid(ASC)) return;

	SavedActiveLastingAbilityTags.Empty();
	LastingAbilityEndListenerHandles.Empty();
	// 遍历所有激活的持续性技能
	const TArray<FGameplayAbilitySpec>& ActivatableSpecs = ASC->GetActivatableAbilities();
	for (const FGameplayAbilitySpec& Spec : ActivatableSpecs)
	{
		if (!Spec.Ability) continue;
		if (Spec.IsActive() && Spec.Ability.IsA(UNeonGameplayAbility_Lasting::StaticClass()))
		{
			FGameplayTagContainer AssetTags = Spec.Ability->GetAssetTags();
			if (AssetTags.Num() > 0)
			{
				FGameplayTag UniqueKeyTag = AssetTags.First();
				SavedActiveLastingAbilityTags.AddUnique(UniqueKeyTag);
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAbilitySystem, Error, TEXT("Found active lasting ability [%s] but unused to save pre-death because it has no Asset Tags."), *Spec.Ability.GetName());
			}
		}
	}
}

void ALyraPlayerState::RegisterEndListenersForSavedAbilities()
{
	if (SavedActiveLastingAbilityTags.IsEmpty()) return;

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	for (const FGameplayTag& AbilityTag : SavedActiveLastingAbilityTags)
	{
		FGameplayMessageListenerHandle ListenerHandle = MessageSubsystem.RegisterListener(AbilityTag, this, &ThisClass::OnLastingAbilityEnded);
		LastingAbilityEndListenerHandles.Add(AbilityTag, ListenerHandle);
	}
}

void ALyraPlayerState::RemoveAndUnregisterListenerForSavedAbilities(FGameplayTag AbilityTag)
{
	if (LastingAbilityEndListenerHandles.Contains(AbilityTag) && SavedActiveLastingAbilityTags.Contains(AbilityTag))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.UnregisterListener(LastingAbilityEndListenerHandles[AbilityTag]);
		LastingAbilityEndListenerHandles.Remove(AbilityTag);
		SavedActiveLastingAbilityTags.Remove(AbilityTag);
	}
}

void ALyraPlayerState::OnLastingAbilityEnded(FGameplayTag AbilityTag, const FLyraInteractionDurationMessage& Message)
{
	// 该消息会在服务器广播, 需要检查是否是自己触发的Ability结束
	if (Message.Instigator != GetPawn()) return;
	RemoveAndUnregisterListenerForSavedAbilities(AbilityTag);
	// 技能结束, 存储冷却数据, 角色复活后需要进入冷却
	FNeonHeroSkillCooldownAndChargeData CooldownData;
	CooldownData.bIsCooldownData = true;
	CooldownData.bIsChargeData = false;
	CooldownData.CooldownDuration = Message.Duration;
	CooldownData.StartServerWorldTimeStamp = GetWorld()->GetTimeSeconds();
	CooldownData.AbilityTag = AbilityTag;
	CooldownData.Priority = 0;
	HeroSkillCooldownAndChargeDatas.AddUnique(CooldownData);
}
#pragma endregion
