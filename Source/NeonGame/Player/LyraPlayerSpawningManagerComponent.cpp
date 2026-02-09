// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraPlayerSpawningManagerComponent.h"
#include "GameFramework/PlayerState.h"
#include "EngineUtils.h"
#include "Engine/PlayerStartPIE.h"
#include "LyraPlayerStart.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "Teams/LyraTeamSubsystem.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "TimerManager.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraPlayerSpawningManagerComponent)

DEFINE_LOG_CATEGORY_STATIC(LogPlayerSpawning, Log, All);

ULyraPlayerSpawningManagerComponent::ULyraPlayerSpawningManagerComponent(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(false);
	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bAllowTickOnDedicatedServer = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void ULyraPlayerSpawningManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();

	FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::OnLevelAdded);

	UWorld* World = GetWorld();
	World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::HandleOnActorSpawned));

	for (TActorIterator<ALyraPlayerStart> It(World); It; ++It)
	{
		if (ALyraPlayerStart* PlayerStart = *It)
		{
			CachedPlayerStarts.Add(PlayerStart);
		}
	}

}

void ULyraPlayerSpawningManagerComponent::OnLevelAdded(ULevel* InLevel, UWorld* InWorld)
{
	if (InWorld == GetWorld())
	{
		for (AActor* Actor : InLevel->Actors)
		{
			if (ALyraPlayerStart* PlayerStart = Cast<ALyraPlayerStart>(Actor))
			{
				ensure(!CachedPlayerStarts.Contains(PlayerStart));
				CachedPlayerStarts.Add(PlayerStart);
			}
		}
	}
}

void ULyraPlayerSpawningManagerComponent::HandleOnActorSpawned(AActor* SpawnedActor)
{
	if (ALyraPlayerStart* PlayerStart = Cast<ALyraPlayerStart>(SpawnedActor))
	{
		CachedPlayerStarts.Add(PlayerStart);
	}
}

// ALyraGameMode Proxied Calls - Need to handle when someone chooses
// to restart a player the normal way in the engine.
//======================================================================

void ULyraPlayerSpawningManagerComponent::OnAllTeamMemberDeathEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	//当所有玩家都死了，就复活第一个死亡的
	//注意事项，因为监听的时死亡完成，死亡开始到死亡完成期间，玩家全部死亡会调用多次
	if (DeathPlayerUIDs.Num() < 1) return;

	AGameStateBase* GameState = GetGameStateChecked<AGameStateBase>();
	if (GameState->PlayerArray.Num() <= 1) return;

	ALyraPlayerState* PlayerState = Cast<ALyraPlayerState>(Payload.Instigator);
	if (!IsValid(PlayerState)) return;

	ULyraTeamSubsystem* TeamSubsystem = GetWorld()->GetSubsystem<ULyraTeamSubsystem>();
	if (!IsValid(TeamSubsystem)) return;

	int32 SelfTeamID = TeamSubsystem->FindTeamFromObject(PlayerState);
	ALyraPlayerState* RespwanState{ nullptr };
	int32 Index{INT32_MAX};
	for (auto& i : GameState->PlayerArray)
	{
		ALyraPlayerState* LPState = Cast<ALyraPlayerState>(i);
		if (!IsValid(LPState)) continue;
		if (PlayerState->GetPlayerUID() == LPState->GetPlayerUID()) continue;
		if (SelfTeamID != TeamSubsystem->FindTeamFromObject(LPState)) continue;
		int32 CurIndex = DeathPlayerUIDs.IndexOfByKey(LPState->GetPlayerUID());
		if (CurIndex != INDEX_NONE && CurIndex < Index)
		{
			RespwanState = LPState;
			Index = CurIndex;
		}
		
	}

	if (!IsValid(RespwanState)) return;
	
	ALyraPlayerController* LyraPC = RespwanState->GetLyraPlayerController();
	if (!IsValid(LyraPC)) return;

	if (UNeonPlayerRespawnComponent* PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
	{
		PlayerRespawnComp->ForcedResurrectionFirstPlayer();
	}
	
}

void ULyraPlayerSpawningManagerComponent::AddToDeathPlayerUIDs(int64 UID)
{
	DeathPlayerUIDs.AddUnique(UID);
}

void ULyraPlayerSpawningManagerComponent::RemoveFromDeathPlayerUIDs(int64 UID)
{
	DeathPlayerUIDs.Remove(UID);
}

AActor* ULyraPlayerSpawningManagerComponent::ChoosePlayerStart(AController* Player)
{
	if (!Player)
	{
		return nullptr;
	}

	// 自定义的玩家出生点查找函数
	AActor* CustomPlayerStart = CustomFindPlayerStart(Player);
	if (IsValid(CustomPlayerStart))
	{
		return CustomPlayerStart;
	}

#if WITH_EDITOR // PlayerStartPIE
	if (APlayerStart* PlayerStart = FindPlayFromHereStart(Player))
	{
		return PlayerStart;
	}
#endif

	// 遍历场景中摆放的默认出生点
	TArray<ALyraPlayerStart*> StarterPoints;
	for (auto StartIt = CachedPlayerStarts.CreateIterator(); StartIt; ++StartIt)
	{
		if (ALyraPlayerStart* Start = (*StartIt).Get())
		{
			StarterPoints.Add(Start);
		}
		else
		{
			StartIt.RemoveCurrent();
		}
	}

	int32 SelfTeamID = INDEX_NONE;
	if (APlayerState* PlayerState = Player->GetPlayerState<APlayerState>())
	{
		// start dedicated spectators at any random starting location, but they do not claim it
		if (PlayerState->IsOnlyASpectator())
		{
			// 当前玩家为旁观者
			if (!StarterPoints.IsEmpty())
			{
				return StarterPoints[FMath::RandRange(0, StarterPoints.Num()-1)];
			}

			return nullptr;
		}
			
		if (UWorld* World = GetWorld())
		{
			if (ULyraTeamSubsystem* TeamSubsystem = World->GetSubsystem<ULyraTeamSubsystem>())
			{
				// 获取阵营ID
				SelfTeamID = TeamSubsystem->FindTeamFromObject(PlayerState);
			}
		}
	}

	// 在候选列表中查找玩家出生点
	AActor* PlayerStart = OnChoosePlayerStart(Player, StarterPoints);
	if (!PlayerStart)
	{
		if (SelfTeamID == INDEX_NONE)
		{
			PlayerStart = GetFirstRandomUnoccupiedPlayerStart(Player, StarterPoints);
		}
		else
		{	// 按TeamID查找对象的出生点
			PlayerStart = GetRandomTeamUnoccupiedPlayerStart(Player, StarterPoints, SelfTeamID);
		}

		if (PlayerStart)
		{
			int32* pGroupID = PlayerTeamToPlayerStartGroup.Find(SelfTeamID);
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ChooseLyraPlayerStart:%s, SelfTeamID:%d, Choose GroupID:%d"), *Player->GetName(), SelfTeamID, (pGroupID !=nullptr ? *pGroupID : -1));
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ChooseLyraPlayerStart:%s, SelfTeamID:%d, StarterPoints.num:%d"), *Player->GetName(), SelfTeamID, StarterPoints.Num());
		}
	}

	if (ALyraPlayerStart* LyraStart = Cast<ALyraPlayerStart>(PlayerStart))
	{
		// 给玩家出生点加上认领标记
		LyraStart->TryClaim(Player);
	}

	return PlayerStart;
}

#if WITH_EDITOR
APlayerStart* ULyraPlayerSpawningManagerComponent::FindPlayFromHereStart(AController* Player)
{
	// Only 'Play From Here' for a player controller, bots etc. should all spawn from normal spawn points.
	if (Player->IsA<APlayerController>())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<APlayerStart> It(World); It; ++It)
			{
				if (APlayerStart* PlayerStart = *It)
				{
					if (PlayerStart->IsA<APlayerStartPIE>())
					{
						// Always prefer the first "Play from Here" PlayerStart, if we find one while in PIE mode
						return PlayerStart;
					}
				}
			}
		}
	}

	return nullptr;
}
#endif

bool ULyraPlayerSpawningManagerComponent::ControllerCanRestart(AController* Player)
{
	bool bCanRestart = true;

	// TODO Can they restart?

	return bCanRestart;
}

void ULyraPlayerSpawningManagerComponent::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	OnFinishRestartPlayer(NewPlayer, StartRotation);
	K2_OnFinishRestartPlayer(NewPlayer, StartRotation);
}

APlayerStart* ULyraPlayerSpawningManagerComponent::GetNearestPlayerStart(const FVector& ReferencePosition) const
{
	if (CachedPlayerStarts.Num() <= 0)
	{
		return nullptr;
	}
	if (CachedPlayerStarts.Num() <= 1)
	{
		return CachedPlayerStarts[0].Get();
	}

	float DistSquare{ MAX_FLT };
	int32 NearestIndex = 0;
	for (int32 i = 0; i < CachedPlayerStarts.Num(); i++)
	{
		float CurDistSquare = FVector::DistSquared(ReferencePosition, CachedPlayerStarts[i]->GetActorLocation());
		if(DistSquare < CurDistSquare)
		{
			continue;
		}
		DistSquare = CurDistSquare;
		NearestIndex = i;
	}
	return CachedPlayerStarts[NearestIndex].Get();
}

#pragma region 复活地图选点逻辑: 指挥中枢复活与队友附近复活
AActor* ULyraPlayerSpawningManagerComponent::CustomFindPlayerStart(AController* Player)
{
	// Begin YK: Command Center Respawn Logic 选择指挥中枢复活
	if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(Player))
	{
		if (UNeonPlayerRespawnComponent* PlayerRespawnComponent = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
		{
			if (AActor* ForcedStart = PlayerRespawnComponent->ConsumeForcedSpawnActor())
			{
				if (ForcedStart->GetWorld() == GetWorld())
				{
					NEON_UE_LOG(this, LogLyra, Log, TEXT("Spawned with Command Center"));
					return ForcedStart;
				}
			}
		}
	}
	// End YK

	// 特殊规则: 当玩家首次出生时, 使用默认出生点逻辑, 故返回nullptr
	ALyraPlayerState* OwnPS = Player->GetPlayerState<ALyraPlayerState>();
	if (!IsValid(OwnPS) || OwnPS->IsFirstSpawn())
	{
		return nullptr;
	}

	// 当玩家列表为空时, 使用默认出生点逻辑
	AGameStateBase* GameState = GetGameStateChecked<AGameStateBase>();
	if (!GameState || GameState->PlayerArray.IsEmpty())
	{
		return nullptr;
	}

	// 读取选中的队友UID
	UNeonPlayerRespawnComponent* PlayerRespawnComponent = Player->FindComponentByClass<UNeonPlayerRespawnComponent>();
	if (!IsValid(PlayerRespawnComponent))
	{
		return nullptr;
	}
	int64 SelectPlayerUID = PlayerRespawnComponent->GetSelectTeammatePlayerUID();

	// 读取阵营ID
	ULyraTeamSubsystem* TeamSubsystem = GetWorld()->GetSubsystem<ULyraTeamSubsystem>();
	if (!IsValid(TeamSubsystem))
	{
		AActor* DefaultPawn = GameState->PlayerArray[0] ? GameState->PlayerArray[0]->GetPawn() : nullptr;
		return DefaultPawn;
	}
	int32 SelfTeamID = TeamSubsystem->FindTeamFromObject(OwnPS);

	// 遍历队友PS数组
	AActor* SelectedPoint = nullptr;
	TArray<ALyraPlayerState*> TeamPSList;
	for (auto & PS : GameState->PlayerArray)
	{
		ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(PS);
		// 过滤特殊状态
		if (!IsValid(LyraPS) || !IsValid(LyraPS->GetPawn()) || LyraPS->IsDeathOrDying())
		{
			continue;
		}

		// 正常逻辑: 命中主动选择的队友
		if (SelectPlayerUID == LyraPS->GetPlayerUID())
		{
			SelectedPoint =  LyraPS->GetPawn();
			break;
		}

		// 记录队友PS
		if (SelfTeamID==TeamSubsystem->FindTeamFromObject(LyraPS))
		{
			TeamPSList.Add(LyraPS);
		}
	}

	// 兜底逻辑, 选择同阵营的队友
	if ((!SelectedPoint||SelectPlayerUID<=0) && !TeamPSList.IsEmpty())
	{
		const int32 RandomIndex = FMath::RandRange(0, TeamPSList.Num() - 1);
		SelectedPoint = TeamPSList[RandomIndex] ? TeamPSList[RandomIndex]->GetPawn() : nullptr;
	}

	return SelectedPoint;
}
#pragma endregion
//================================================================

void ULyraPlayerSpawningManagerComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void ULyraPlayerSpawningManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			AllTeamMemberDeathEventHandle = MessageSubsystem.RegisterListener(GlobalTags->EventTag_Team_AllTeamMemberDeath, this, &ThisClass::OnAllTeamMemberDeathEvent);
		}
	}
}

void ULyraPlayerSpawningManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.UnregisterListener(AllTeamMemberDeathEventHandle);
	}
	Super::EndPlay(EndPlayReason);
}

APlayerStart* ULyraPlayerSpawningManagerComponent::GetFirstRandomUnoccupiedPlayerStart(AController* Controller, const TArray<ALyraPlayerStart*>& StartPoints) const
{
	if (Controller)
	{
		TArray<ALyraPlayerStart*> UnOccupiedStartPoints;
		TArray<ALyraPlayerStart*> OccupiedStartPoints;

		for (ALyraPlayerStart* StartPoint : StartPoints)
		{
			ELyraPlayerStartLocationOccupancy State = StartPoint->GetLocationOccupancy(Controller);

			switch (State)
			{
				case ELyraPlayerStartLocationOccupancy::Empty:
					UnOccupiedStartPoints.Add(StartPoint);
					break;
				case ELyraPlayerStartLocationOccupancy::Partial:
					OccupiedStartPoints.Add(StartPoint);
					break;

			}
		}

		if (UnOccupiedStartPoints.Num() > 0)
		{
			return UnOccupiedStartPoints[FMath::RandRange(0, UnOccupiedStartPoints.Num() - 1)];
		}
		else if (OccupiedStartPoints.Num() > 0)
		{
			return OccupiedStartPoints[FMath::RandRange(0, OccupiedStartPoints.Num() - 1)];
		}
	}

	return nullptr;
}

APlayerStart* ULyraPlayerSpawningManagerComponent::GetRandomTeamUnoccupiedPlayerStart(AController* Controller, const TArray<ALyraPlayerStart*>& StartPoints, int32 TeamID)
{
	if (Controller)
	{
		TArray<ALyraPlayerStart*> UnOccupiedStartPoints;
		TArray<ALyraPlayerStart*> OccupiedStartPoints;
		
		int32 PlayerStartGroupID = -1;
		if (PlayerTeamToPlayerStartGroup.Contains(TeamID))
		{
			PlayerStartGroupID = PlayerTeamToPlayerStartGroup[TeamID];
		}

		for (ALyraPlayerStart* StartPoint : StartPoints)
		{
			if(StartPoint == nullptr)
				continue;

			ELyraPlayerStartLocationOccupancy State = StartPoint->GetLocationOccupancy(Controller);
			switch (State)
			{
			case ELyraPlayerStartLocationOccupancy::Empty:
			{
				if ((PlayerStartGroupID == -1) || (PlayerStartGroupID == StartPoint->GetGroupID()))
				{
					UnOccupiedStartPoints.Add(StartPoint);
				}
				break;
			}
			case ELyraPlayerStartLocationOccupancy::Partial:
			{
				if ((PlayerStartGroupID == -1) || (PlayerStartGroupID == StartPoint->GetGroupID()))
				{
					OccupiedStartPoints.Add(StartPoint);
				}
				break;
			}
			}
		}
		if (UnOccupiedStartPoints.Num() > 0)
		{
			if (ALyraPlayerStart* ChoosedPlayerStart = UnOccupiedStartPoints[FMath::RandRange(0, UnOccupiedStartPoints.Num() - 1)])
			{
				if(PlayerStartGroupID == -1)
					PlayerTeamToPlayerStartGroup.Add(TeamID, ChoosedPlayerStart->GetGroupID());
				return ChoosedPlayerStart;
			}
			
		}
		else if (OccupiedStartPoints.Num() > 0)
		{
			if (ALyraPlayerStart* ChoosedPlayerStart = OccupiedStartPoints[FMath::RandRange(0, OccupiedStartPoints.Num() - 1)])
			{
				if (PlayerStartGroupID == -1)
					PlayerTeamToPlayerStartGroup.Add(TeamID, ChoosedPlayerStart->GetGroupID());
				return ChoosedPlayerStart;
			}
		}
	}

	return nullptr;
}
