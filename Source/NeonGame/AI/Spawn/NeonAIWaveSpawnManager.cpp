// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAIWaveSpawnManager.h"

#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/Actor.h"
#include "NavigationSystem.h"
#include "GameFramework/Character.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAICommon.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Base/Character/NeonCharacterBase.h"
#include "AI/Character/NeonAICharacter.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Tools/NeonLogSetting.h"

// Sets default values
ANeonAIWaveSpawnManager::ANeonAIWaveSpawnManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = 0;
	WaveIndex = -1;
	TimeCount = 0.0f;
	IsStop = true;
	SpawnTotalCount = 0;
	SpawnAIKilledCount = 0;
}

// Called when the game starts or when spawned
void ANeonAIWaveSpawnManager::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority() && WaveStartWhenBeginPlay)
	{
		WaveSpawnManagerStart();
	}
}

// Called every frame
void ANeonAIWaveSpawnManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsStop && HasAuthority() && AIWaveSpawnDataList.Num() > 0)
	{
		TimeCount += DeltaTime;
		bool IsSpawnRequire = false;
		if (WaveIndex == -1 && TimeCount > DelayForFirstSpawn)
		{
			IsSpawnRequire = true;
		}
		else if (WaveIndex >= 0 && WaveIndex < AIWaveSpawnDataList.Num() && TimeCount > AIWaveSpawnDataList[WaveIndex].NextWaveDelayTime)
		{
			IsSpawnRequire = true;
		}

		if (IsSpawnRequire)
		{
			++WaveIndex;
			if (IsSpawningInWavesCycle)
				WaveIndex %= AIWaveSpawnDataList.Num();
			InternalWaveSpawn(AIWaveSpawnDataList[WaveIndex]);
			TimeCount = 0.0f;
			if (!IsSpawningInWavesCycle && WaveIndex + 1 == AIWaveSpawnDataList.Num())
			{// 已经刷新结束，发通知
				OnSpawnManagerEnd.Broadcast(SpawnTotalCount);
				IsStop = true;
			}
		}
	}
}

void ANeonAIWaveSpawnManager::WaveSpawnManagerStart()
{
	WaveIndex = -1;
	TimeCount = 0.0f;
	IsStop = false;
	SpawnTotalCount = 0;
	SpawnAIKilledCount = 0;
	if(OnSpawnManagerStart.IsBound())
		OnSpawnManagerStart.Broadcast();
}

void ANeonAIWaveSpawnManager::WaveSpawnManagerStop()
{
	IsStop = true;
}

void ANeonAIWaveSpawnManager::InternalWaveSpawn(const FAIWaveSpawnData& WaveSpawnData)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! World is null."));
		return;
	}

	int32 PCNum = UGameplayStatics::GetNumPlayerControllers(World);
	if (PCNum <= 0)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! PCNum is 0."));
		return;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! NavSys is null."));
		return;
	}

	TArray<ACharacter*> Players; // 缓存当前Alive的角色
	for (int i = 0; i < PCNum; ++i)
	{
		ACharacter* ChooseCharacter = UGameplayStatics::GetPlayerCharacter(World, i);
		if (ChooseCharacter && !ChooseCharacter->IsPendingKillPending())
		{
			Players.Add(ChooseCharacter);
		}
	}
	if (Players.Num() == 0)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! Players.Num is 0."));
		return;
	}

	if (AISpawnSubsystem == nullptr)
		AISpawnSubsystem = GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>();
	if (AISpawnSubsystem == nullptr)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! UNeonAISpawnSubsystem is null."));
		return;
	}
	
	int32 PlayerIndex = 0;
	FNeonAISpawnResult Result;

	for (const FAISpawnData& SpawnData : WaveSpawnData.AISpawnDataList)
	{
		for (int32 k = 0; k < SpawnData.SpawnCount; ++k)
		{
			if (SpawnData.ControllClass == nullptr || SpawnData.PawnClass == nullptr)
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("InternalWaveSpawn Failed! SpawnData.ControllClass or SpawnData.PawnClas is null."));
				continue;
			}

			if (SpawnTotalCount - SpawnAIKilledCount >= MaxAliveAILimit)
			{
				continue;
			}

			ACharacter* Player = Players[PlayerIndex];
			FTransform RandomPointTransform;

			if (GetRandomSpawnPoint(NavSys, Player, RandomPointTransform))
			{
				FNeonAISpawnParameters SpawnParameters;
				SpawnParameters.PawnClass = SpawnData.PawnClass;
				SpawnParameters.RuntimeParameters.SpawnTransform = RandomPointTransform;
				Result = AISpawnSubsystem->SpawnAI(SpawnParameters);
				if (Result.SpawnSuccess)
				{
					++SpawnTotalCount;
					ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
					if (AICharacter)
					{
						if (ChangeBornOnTheGround >= 0)
						{
							AICharacter->bBornOnTheGround = ChangeBornOnTheGround > 0;
						}
						
						AICharacter->OnCharacterDeath.AddDynamic(this, &ThisClass::OnSpawnedAIDead);
					}
					Result.Pawn->SetHidden(HideTargetWhenSpawn);
					SpawnedAICharacters.Add(Result.Pawn);
				}
			}
			PlayerIndex = (PlayerIndex + 1) % Players.Num();
		}
	}
}

bool ANeonAIWaveSpawnManager::GetRandomSpawnPoint(UNavigationSystemV1* NavSys, ACharacter* Player, FTransform& OutTransform)
{
	if (NavSys == nullptr || Player == nullptr)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("GetRandomSpawnPoint Failed! NavSys or Player is null."));
		return false;
	}

	// 获取选中玩家的位置
	FVector ChosenPlayerLocation = Player->GetActorLocation();
	FNavLocation RandomNavLocation;
	bool bSuccess = false;
	for (int i = 0; i < ReachablePointRandomTimes; ++i)
	{
		bSuccess = NavSys->GetRandomReachablePointInRadius(ChosenPlayerLocation, SpawnRadius, RandomNavLocation);
		if (bSuccess)
			break;
	}

	if (!bSuccess)
	{
		for (int i = 0; i < NavigationPointRandomTimes; ++i)
		{
			bSuccess = NavSys->GetRandomPointInNavigableRadius(ChosenPlayerLocation, SpawnRadius, RandomNavLocation);
			if (bSuccess)
				break;
		}
	}

	if (bSuccess)
	{// 如果成功获取到可导航的随机位置
		OutTransform.SetLocation(RandomNavLocation.Location);
		OutTransform.SetRotation(FQuat(FRotator(0.0f, FMath::RandRange(-180.0f, 180.0f), 0.0f))); //朝向先随机，看后续需求

		return true;
	}
	else
	{// 报失败提示
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("RandomSpawnPoint Failed! Choose Player %s, Loc %s"), *Player->GetName(), *ChosenPlayerLocation.ToCompactString());
	}

	return false;
}

void ANeonAIWaveSpawnManager::OnSpawnedAIDead(ACharacter* Character)
{
	++SpawnAIKilledCount;
	bool bAllSpawnedAIDead = false;
	if (RequireKillAICount > 0 && SpawnAIKilledCount == RequireKillAICount)
	{
		bAllSpawnedAIDead = true;
		WaveSpawnManagerStop();
	}
	else if (RequireKillAICount == 0 && IsStop && SpawnAIKilledCount == SpawnTotalCount)
	{
		bAllSpawnedAIDead = true;
	}

	SpawnedAICharacters.Remove(Character);

	if (bAllSpawnedAIDead)
	{
		OnAllSpawnedAIDead.Broadcast(SpawnAIKilledCount);
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
		MessageSubsystem.BroadcastMessage(MissionEndGameplayTag, FNeonAIKilledResult(SpawnAIKilledCount));

		if (ClearRemainingAIWhenMissionEnd)
		{
			for (TObjectPtr<APawn> Pawn : SpawnedAICharacters)
			{
				// 获取控制器并销毁
				if (Pawn)
				{
					AController* Controller = Pawn->GetController();
					if (Controller)
					{
						Controller->Destroy();
					}
					// 销毁Pawn
					Pawn->Destroy();
				}
			}
			SpawnedAICharacters.Empty();
		}
	}
}