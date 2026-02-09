#include "NeonAIVolume_BossArea.h"
#include "NeonRestartSpawnVolume.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"

#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Character/LyraCharacter.h"
#include "Components/BrushComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerStart.h"
#include "Messages/LyraVerbMessage.h"
#include "Player/LyraPlayerController.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

ANeonAIVolume_BossArea::ANeonAIVolume_BossArea()
{
	bReplicates = false;
	bNetLoadOnClient = false;
	//仅服务器有
}

bool ANeonAIVolume_BossArea::GetRandomPointInVolumeByLocation(FVector& RandPoint, FVector Origin, float CharacterRadius,
	float HalfHeight)
{
	FRotator Rotator = FRotator::ZeroRotator;
	TArray<FVector> FindPoints;

	#pragma region 团灭检测
	if (GetIsTeamWipe())
	{
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::TeamWipe Respawn"));
		if (TeamWipeRespawnLocations.Num() > 0)
		{
			RandPoint = GetRandomRespawnPointAfterTeamWipe();
			return true;
		}
		NEON_UE_LOG(this, LogNeonAIVolume, Warning, TEXT("BossArea::TeamWipeRespawnLocations Is Empty!!!"));
	}
	#pragma endregion 团灭检测
	
	for (int32 Yaw = 0; Yaw < 360; Yaw += 45)
	{
		Rotator.Yaw = Yaw;
		FVector Dir = Rotator.Vector();
		//8个方向从近到远搜索合适的点 再随机选择一个点
		for (int32 Index = 1; Index <= FindMaxNum; ++Index)
		{
			int32 FindDist = Index * FindIntervalDist;
			FVector NewLocation = Origin + Dir * (FindDist + CharacterRadius);
			CheckPointInVolume(FindPoints, NewLocation);
		}
	}
	
	if (FindPoints.Num() > 0)
	{
		int32 RandIndex = FMath::RandRange(0, FindPoints.Num() - 1);
		FVector Temp = FindPoints[RandIndex];
		float ReferZ = GetActorLocation().Z;
		FHitResult HitResult;
		bool bHit = UKismetSystemLibrary::LineTraceSingleForObjects(this, {Temp.X, Temp.Y, ReferZ + FindFloorHeight}, {Temp.X, Temp.Y, ReferZ - FindFloorHeight}, {FloorObjectType}, false, {}, EDrawDebugTrace::None, HitResult, true);
		if (bHit)
		{
			RandPoint = HitResult.ImpactPoint;
			RandPoint.Z += HalfHeight;
			return true;
		}
	}
	return false;
}

FVector ANeonAIVolume_BossArea::GetRandomRespawnPointAfterTeamWipe()
{
	if (TeamWipeRespawnLocations.Num() > 0)
	{
		FTransform Ts;
		if (TeamWipeRespawnLocations[FMath::RandRange(0,TeamWipeRespawnLocations.Num()-1)]->GetSpawnLocation(Ts))
		{
			return Ts.GetLocation();
		}
	}
	NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::GetRandomRespawnPointAfterTeamWipe Error!!!"));
	return FVector().Zero();
}

//获取是否团灭
bool ANeonAIVolume_BossArea::GetIsTeamWipe()
{
	return bIsTeamWipe;
}

void ANeonAIVolume_BossArea::CheckPointInVolume(TArray<FVector>& FindPoints, const FVector& Location) const
{
	float DistanceSqr;
	FVector ClosestPoint;
	GetBrushComponent()->GetSquaredDistanceToCollision(Location, DistanceSqr, ClosestPoint);
	if (DistanceSqr <= .0f)
	{
		FindPoints.Add(Location);
	}
}

//判断点是否在体积内
bool ANeonAIVolume_BossArea::CheckPointIsInVolume(const FVector& Location) const
{
	float DistanceSqr;
	FVector ClosestPoint;
	GetBrushComponent()->GetSquaredDistanceToCollision(Location, DistanceSqr, ClosestPoint);
	if (DistanceSqr <= .0f)
	{
		return true;
	}
	return false;
}

//角色开始死亡
void ANeonAIVolume_BossArea::HandlePlayerDeathStart(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	ALyraCharacter* Player = Cast<ALyraCharacter>(Payload.Instigator);
	if (!Player) return;
	ALyraPlayerController* PC = Player->GetLyraPlayerController();
	if (PC)
	{
		PlayersInVolume.Remove(PC);
		CheckIfTeamWipe();
	}
}

//角色完成复活
void ANeonAIVolume_BossArea::HandlePlayerRespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	ALyraCharacter* Player = Cast<ALyraCharacter>(Payload.Instigator);
	if (!Player) return;
	ALyraPlayerController* PC = Player->GetLyraPlayerController();
	if (PC && CheckPointIsInVolume(Player->GetActorLocation()))
	{
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::Player %s RespawnInBossArea"), *Player->GetName());
		PlayersInVolume.AddUnique(PC);
	}
}

void ANeonAIVolume_BossArea::SetOwnerBoss(ANeonAICharacter* InBoss)
{
	//仅Server 
	if (Boss.Get())
	{
		return;
	}
	Boss = InBoss;
	if (Boss.Get())
	{
		if (ANeonAIController* AIController = Cast<ANeonAIController>(Boss->GetController()))
		{
			AIController->GetBehaviorChangeDelegate().AddUniqueDynamic(this, &ANeonAIVolume_BossArea::OnBossBehaviorTagChange);
		}
		Boss->OnCharacterDeath.AddUniqueDynamic(this, &ANeonAIVolume_BossArea::OnBossDead);
	}
}

//检测是否团灭
void ANeonAIVolume_BossArea::CheckIfTeamWipe()
{
	if (PlayersInVolume.Num() <= 0 && bBossFightStart)
	{
		OnTeamWipe();
	}
}

//团灭逻辑
void ANeonAIVolume_BossArea::OnTeamWipe()
{
	if (!bIsTeamWipe)
	{
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::OnTeamWipe"));
   		bIsTeamWipe = true;
		bBossFightStart = false;
		// 目前只向DS和Standalone广播事件
		FLyraVerbMessage Message;
		Message.Verb = FGameplayTag::RequestGameplayTag(FName("Event.Task.ResetBossRoom"));
  		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
		//Client广播暂时关闭
		// ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
		// if (IsValid(GameState))
		// {
		// 	GameState->MulticastReliableMessageToClients(Message);
		// }
	}
}

void ANeonAIVolume_BossArea::BeginPlay()
{
	Super::BeginPlay();
	if (TeamWipeRespawnLocations.Num() <= 0)
	{
		NEON_UE_LOG(this, LogNeonAIVolume, Warning, TEXT("BossArea::TeamWipeRespawnLocations IS Empty!!!"));
	}
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (GlobalSettings)
	{//绑定角色开始死亡和复活完成的事件
		DeathStartEventHandle = UGameplayMessageSubsystem::Get(GetWorld()).RegisterListener(GlobalSettings->EventTag_Player_OnDeathStarted, this, &ThisClass::HandlePlayerDeathStart);
		RespawnCompleteEventHandle = UGameplayMessageSubsystem::Get(GetWorld()).RegisterListener(GlobalSettings->EventTag_Respawn_Complete, this, &ThisClass::HandlePlayerRespawnComplete);
	}
	
}

//玩家进入到Boss房间
void ANeonAIVolume_BossArea::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	ALyraCharacter* Player = Cast<ALyraCharacter>(OtherActor);
	if (!Player) return;
	ALyraPlayerController* PC = Player->GetLyraPlayerController();
	if (PC)
	{
		if (PlayersInVolume.Num() <= 0)
		{//首次进入
			bIsTeamWipe = false;
		}
		PlayersInVolume.AddUnique(PC);
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::Player %s enter boss room"), *Player->GetName());
	}
}

void ANeonAIVolume_BossArea::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	ALyraCharacter* Player = Cast<ALyraCharacter>(OtherActor);
	if (!Player) return;
	ALyraPlayerController* PC = Player->GetLyraPlayerController();
	if (PC)
	{
		PlayersInVolume.Remove(PC);
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::Player %s Leave boss room"), *Player->GetName());
	}
}

void ANeonAIVolume_BossArea::OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior,
	FGameplayTag NewBehavior)
{
	//Boss进入战斗状态
	const UNeonAIBehaviorSettings* BehaviorSetting = GetDefault<UNeonAIBehaviorSettings>();
	if (NewBehavior == BehaviorSetting->BehaviorCombatTag)
	{
		bBossFightStart = true;
		NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("BossArea::Boss Area Fight Start"));
	}
}

void ANeonAIVolume_BossArea::OnBossDead(ACharacter* Character)
{//BOSS死亡，战斗结束
	bBossFightStart = false;
	bIsTeamWipe = false;
}


