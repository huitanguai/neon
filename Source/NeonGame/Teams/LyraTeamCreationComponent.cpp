// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraTeamCreationComponent.h"
#include "GameModes/LyraExperienceManagerComponent.h"
#include "LyraTeamPublicInfo.h"
#include "LyraTeamPrivateInfo.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacter.h"
#include "Engine/World.h"
#include "GameModes/LyraGameMode.h"
#include "Messages/LyraVerbMessage.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Inventory/LyraInventoryManagerComponent.h"
//#include "UnLua.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"


#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraTeamCreationComponent)


void FNeonTeamPlayerInfo::AddPlayer(APlayerState* PS)
{
	if (PS)
	{
		PlayerList.AddUnique(PS);
	}
}

ULyraTeamCreationComponent::ULyraTeamCreationComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PublicTeamInfoClass = ALyraTeamPublicInfo::StaticClass();
	PrivateTeamInfoClass = ALyraTeamPrivateInfo::StaticClass();
	bIsPlayerAtSameTeam = false;
}

#if WITH_EDITOR
EDataValidationResult ULyraTeamCreationComponent::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	//@TODO: TEAMS: Validate that all display assets have the same properties set!

	return Result;
}
#endif

void ULyraTeamCreationComponent::BeginPlay()
{
	Super::BeginPlay();

	// Listen for the experience load to complete
	AGameStateBase* GameState = GetGameStateChecked<AGameStateBase>();
	ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
	check(ExperienceComponent);
	ExperienceComponent->CallOrRegister_OnExperienceLoaded_HighPriority(FOnLyraExperienceLoaded::FDelegate::CreateUObject(this, &ThisClass::OnExperienceLoaded));

	// 在DS侧监听玩家死亡事件
	if (HasAuthority())
	{
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			DeathEventHandle = MessageSubsystem.RegisterListener(GlobalTags->EventTag_Respawn_DeathStart, this, &ThisClass::OnPlayerDeathEvent);
			DeathFinishedEventHandle = MessageSubsystem.RegisterListener(GlobalTags->EventTag_Player_OnDeathFinished, this, &ThisClass::OnPlayerDeathFinishedEvent);
		}
	}
}

void ULyraTeamCreationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.UnregisterListener(DeathEventHandle);
		MessageSubsystem.UnregisterListener(DeathFinishedEventHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void ULyraTeamCreationComponent::OnExperienceLoaded(const ULyraExperienceDefinition* Experience)
{
#if WITH_SERVER_CODE
	if (HasAuthority())
	{
		ServerCreateTeams();
		ServerAssignPlayersToTeams();
	}
#endif
}

#if WITH_SERVER_CODE

void ULyraTeamCreationComponent::ServerCreateTeams()
{
	for (const auto& KVP : TeamsToCreate)
	{
		const int32 TeamId = KVP.Key;
		ServerCreateTeam(TeamId, KVP.Value);
	}
}

void ULyraTeamCreationComponent::ServerAssignPlayersToTeams()
{
	// Assign players that already exist to teams
	AGameStateBase* GameState = GetGameStateChecked<AGameStateBase>();
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(PS))
		{
			ServerChooseTeamForPlayer(LyraPS);
		}
	}

	// Listen for new players logging in
	ALyraGameMode* GameMode = Cast<ALyraGameMode>(GameState->AuthorityGameMode);
	check(GameMode);

	// Called from ALyraGameMode::GenericPlayerInitialization(AController* NewPlayer)
	GameMode->OnGameModePlayerInitialized.AddUObject(this, &ThisClass::OnPlayerInitialized);
}

void ULyraTeamCreationComponent::ServerChooseTeamForPlayer(ALyraPlayerState* PS)
{
	if (PS->IsOnlyASpectator())
	{
		// 观战者不设阵营ID
		PS->SetGenericTeamId(FGenericTeamId::NoTeam);
	}
	else
	{
		// 判断是否将玩家置于相同阵营, 若是都置为TeamID=1, 否则则获取当前人数最少的阵营
		const FGenericTeamId TeamID = IntegerToGenericTeamId(bIsPlayerAtSameTeam ? 1 : GetLeastPopulatedTeamID());
		PS->SetGenericTeamId(TeamID);

		// 将玩家添加到阵营列表
		AddPlayerToListByTeamID(TeamID.GetId(), PS);
	}
}

void ULyraTeamCreationComponent::OnPlayerInitialized(AGameModeBase* GameMode, AController* NewPlayer)
{
	check(NewPlayer);
	check(NewPlayer->PlayerState);
	if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(NewPlayer->PlayerState))
	{
		ServerChooseTeamForPlayer(LyraPS);
	}
}

void ULyraTeamCreationComponent::ServerCreateTeam(int32 TeamId, const FNeonBaseTeamInfo& NeonBaseTeamInfo)
{
	check(HasAuthority());

	//@TODO: ensure the team doesn't already exist

	UWorld* World = GetWorld();
	check(World);

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ALyraTeamPublicInfo* NewTeamPublicInfo = World->SpawnActor<ALyraTeamPublicInfo>(PublicTeamInfoClass, SpawnInfo);
	checkf(NewTeamPublicInfo != nullptr, TEXT("Failed to create public team actor from class %s"), *GetPathNameSafe(*PublicTeamInfoClass));
	NewTeamPublicInfo->SetTeamId(TeamId);
	NewTeamPublicInfo->SetNeonBaseTeamInfo(NeonBaseTeamInfo);

	ALyraTeamPrivateInfo* NewTeamPrivateInfo = World->SpawnActor<ALyraTeamPrivateInfo>(PrivateTeamInfoClass, SpawnInfo);
	checkf(NewTeamPrivateInfo != nullptr, TEXT("Failed to create private team actor from class %s"), *GetPathNameSafe(*PrivateTeamInfoClass));
	NewTeamPrivateInfo->SetTeamId(TeamId);
}

int32 ULyraTeamCreationComponent::GetLeastPopulatedTeamID() const
{
	const int32 NumTeams = TeamsToCreate.Num();
	if (NumTeams > 0)
	{
		TMap<int32, uint32> TeamMemberCounts;
		TeamMemberCounts.Reserve(NumTeams);

		for (const auto& KVP : TeamsToCreate)
		{
			const int32 TeamId = KVP.Key;
			const FNeonBaseTeamInfo& TeamInfo = KVP.Value;
			if (!TeamInfo.bIsMonsterTeam)
			{
				TeamMemberCounts.Add(TeamId, 0);
			}
		}

		AGameStateBase* GameState = GetGameStateChecked<AGameStateBase>();
		for (APlayerState* PS : GameState->PlayerArray)
		{
			if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(PS))
			{
				const int32 PlayerTeamID = LyraPS->GetTeamId();

				if ((PlayerTeamID != INDEX_NONE) && !LyraPS->IsInactive())	// do not count unassigned or disconnected players
				{
					check(TeamMemberCounts.Contains(PlayerTeamID))
					TeamMemberCounts[PlayerTeamID] += 1;
				}
			}
		}

		// sort by lowest team population, then by team ID
		int32 BestTeamId = INDEX_NONE;
		uint32 BestPlayerCount = TNumericLimits<uint32>::Max();
		for (const auto& KVP : TeamMemberCounts)
		{
			const int32 TestTeamId = KVP.Key;
			const uint32 TestTeamPlayerCount = KVP.Value;

			if (TestTeamPlayerCount < BestPlayerCount)
			{
				BestTeamId = TestTeamId;
				BestPlayerCount = TestTeamPlayerCount;
			}
			else if (TestTeamPlayerCount == BestPlayerCount)
			{
				if ((TestTeamId < BestTeamId) || (BestTeamId == INDEX_NONE))
				{
					BestTeamId = TestTeamId;
					BestPlayerCount = TestTeamPlayerCount;
				}
			}
		}

		return BestTeamId;
	}

	return INDEX_NONE;
}
#endif	// WITH_SERVER_CODE

bool ULyraTeamCreationComponent::GetPlayerListByTeamID(int32 TeamID, TArray<APlayerState*>& PlayerList)
{
	TArray<APlayerState*> OutPlayerList;

	if (!TeamPlayerList.IsEmpty())
	{
		if (FNeonTeamPlayerInfo* TeamPlayerInfo = TeamPlayerList.FindByKey(TeamID))
		{
			PlayerList = TeamPlayerInfo->GetPlayerList();
			return true;
		}
	}

	return false;
}

void ULyraTeamCreationComponent::AddPlayerToListByTeamID(int32 TeamID, APlayerState* PlayerState)
{
	int32 Index = TeamPlayerList.IndexOfByKey(TeamID);
	if (Index != INDEX_NONE)
	{
		TeamPlayerList[Index].AddPlayer(PlayerState);
	}
	else
	{
		FNeonTeamPlayerInfo TeamPlayerInfo(TeamID);
		TeamPlayerInfo.AddPlayer(PlayerState);
		TeamPlayerList.Add(TeamPlayerInfo);
	}

	// Todo: 处理玩家切换阵营的情形
}

bool ULyraTeamCreationComponent::IsAllTeamMemberDeath(int32 TeamID)
{
	TArray<APlayerState*> PlayerList;
	bool bAllPlayerDead = true;
	if (GetPlayerListByTeamID(TeamID, PlayerList))
	{
		for (APlayerState* PS : PlayerList)
		{
			if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(PS))
			{
				// 如果有一个玩家未阵亡, 立即返回false
				if (!LyraPS->IsDeathOrDying())
				{
					bAllPlayerDead = false;
					break; 
				}
			}
		}
	}

	return bAllPlayerDead;
}

bool ULyraTeamCreationComponent::IsAllTeamMemberOutOfResurre(int32 TeamID)
{
	TArray<APlayerState*> PlayerList;
	bool bOutOfItem = true;
	if (GetPlayerListByTeamID(TeamID, PlayerList))
	{
		for (APlayerState* PS : PlayerList)
		{
			if (ULyraInventoryManagerComponent* InventorMgrComp = PS->FindComponentByClass<ULyraInventoryManagerComponent>())
			{
				if (InventorMgrComp->GetTotalItemCountByConfigID(ResurreItemID) > 0 || InventorMgrComp->GetTotalItemCountByConfigID(ResurrectItemIDFree) > 0)
				{
					bOutOfItem = false;
					break;
				}
			}
			
		}
	}

	return bOutOfItem;
}

int32 ULyraTeamCreationComponent::GetAllTeamMemberResurreItemCount(int32 TeamID)
{
	int32 Count = 0;
	TArray<APlayerState*> PlayerList;
	if (GetPlayerListByTeamID(TeamID, PlayerList))
	{
		for (APlayerState* PS : PlayerList)
		{
			if (ULyraInventoryManagerComponent* InventorMgrComp = PS->FindComponentByClass<ULyraInventoryManagerComponent>())
			{
				Count += InventorMgrComp->GetTotalItemCountByConfigID(ResurreItemID);
			}	
		}
	}

	return Count;
}

void ULyraTeamCreationComponent::OnPlayerDeathEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	// DS逻辑
	if (!HasAuthority())
	{
		return;
	}

	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(Payload.Instigator);
	if (!LyraPC)
	{
		return;
	}

	ALyraPlayerState* LyraPS = LyraPC->GetLyraPlayerState();
	if (!LyraPS)
	{
		return;
	}

	bool bAllPlayerDead = IsAllTeamMemberDeath(LyraPS->GetTeamId());
	bool bAllPlayerOutOf = IsAllTeamMemberOutOfResurre(LyraPS->GetTeamId());

	if (bAllPlayerDead && bAllPlayerOutOf && bEnableMissionJudgment)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, bAllPlayerDead && bAllPlayerOutOfResurre"), __FUNCTION__);
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_ALLPLAYER_ONDEATH");
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.AllplayerOnDeath"));

		//游戏结束的处理
		OnGameOver();
		MessageSubsystem.BroadcastMessage(MyTag, FLyraVerbMessage());
	}
}

void ULyraTeamCreationComponent::OnPlayerDeathFinishedEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	// DS逻辑
	if (!HasAuthority())
	{
		return;
	}
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Payload.Instigator);
	if (!LyraCharacter)
	{
		return;
	}
	// Bot暂时跳过
	if (LyraCharacter->IsBotControlled())
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, BotControlled"), __FUNCTION__);
		return;
	}
	ALyraPlayerController* LyraPC = LyraCharacter->GetLyraPlayerController();
	if (!LyraPC)
	{
		return;
	}

	ALyraPlayerState* LyraPS = LyraPC->GetLyraPlayerState();
	if (!LyraPS)
	{
		return;
	}

	bool bAllPlayerDead = IsAllTeamMemberDeath(LyraPS->GetTeamId());
	bool bAllPlayerOutOf = IsAllTeamMemberOutOfResurre(LyraPS->GetTeamId());
	if (bAllPlayerDead && !bAllPlayerOutOf)
	{
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			FLyraVerbMessage Message;
			Message.Instigator = LyraPS;
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			MessageSubsystem.BroadcastMessage(GlobalTags->EventTag_Team_AllTeamMemberDeath, Message);
		}
	}
}

void ULyraTeamCreationComponent::OnGameOver()
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(DeathFinishedEventHandle);
}

bool ULyraTeamCreationComponent::IsDayTime_Implementation()
{
	return true;
}