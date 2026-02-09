
#include "NeonAISpawnVolume.h"

#include "AIController.h"
#include "NavigationData.h"
#include "AI/NavigationSystemBase.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/ArrowComponent.h"
#include "Engine/Texture2D.h"
#include "Components/CapsuleComponent.h"
#include "Components/BillboardComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "Streaming/LevelStreamingDelegates.h"
#include "Engine/LevelStreaming.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"

#include "AI/NeonAICommon.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/NeonAILog.h"
#include "Tools/NeonLogSetting.h"

////////////////////////////////////////AAISpawnPoint///////////////////////////////////////////////////
AAISpawnPoint::AAISpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	bIsEditorOnlyActor = false;
	//bNetLoadOnClient = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneComp"));
	if(RootComponent != nullptr)
	{
		RootComponent->bHiddenInGame = true;
		RootComponent->SetShouldUpdatePhysicsVolume(false);
		RootComponent->Mobility = EComponentMobility::Static;
		SetRootComponent(RootComponent);
	}

#if WITH_EDITOR
	SpriteComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (!IsRunningCommandlet() && SpriteComponent != nullptr)
	{
		// Structure to hold one-time initialization
		struct FConstructorStatics
		{
			ConstructorHelpers::FObjectFinderOptional<UTexture2D> IconTextureObject;
			FName AISpawnPoint;
			FText AISpawnPointName;
			FConstructorStatics()
				: IconTextureObject(TEXT("/Engine/EditorResources/Spawn_Point"))
				, AISpawnPoint(TEXT("AISpawnPoint"))
				, AISpawnPointName(NSLOCTEXT("SpriteCategory", "AISpawnPoint", "AISpawnPoint"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;
		SpriteComponent->Sprite = ConstructorStatics.IconTextureObject.Get();

		SpriteComponent->bHiddenInGame = true;
		SpriteComponent->bIsScreenSizeScaled = true;
		SpriteComponent->SpriteInfo.Category = ConstructorStatics.AISpawnPoint;
		SpriteComponent->SpriteInfo.DisplayName = ConstructorStatics.AISpawnPointName;
		SpriteComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		SpriteComponent->SetShouldUpdatePhysicsVolume(false);
		SpriteComponent->Mobility = EComponentMobility::Static;
		SpriteComponent->SetupAttachment(GetRootComponent());
	}

	ArrowComponent = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (ArrowComponent)
	{
		ArrowComponent->SetupAttachment(GetRootComponent());
		ArrowComponent->ArrowSize = 1.0f;
		ArrowComponent->bTreatAsASprite = true;
		ArrowComponent->bIsEditorOnly = true;
		ArrowComponent->SetArrowColor(FColor(0, 200, 255));
		ArrowComponent->bIsScreenSizeScaled = true;
	}
#endif //WITH_EDITOR
}

////////////////////////////////////////AAISpawnVolume///////////////////////////////////////////////////
AAISpawnVolume::AAISpawnVolume(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bColored = true;
	SpawnedCnt = 0;
	CustomSpawnPointIndex = 0;
	//if (IsRunningDedicatedServer())
	{
		OnActorBeginOverlap.AddDynamic(this, &AAISpawnVolume::OnOverlapBegin);
		OnActorEndOverlap.AddDynamic(this, &AAISpawnVolume::OnOverlapEnd);
	}
}

void AAISpawnVolume::BeginPlay()
{
	Super::BeginPlay();
	ConfigVariableOverload();
	//InitCustomNavPoints();
	//bSpawned = false;
	if (bAutoSpawn && HasAuthority()) 
		DoSpawning();
}

void AAISpawnVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SpawnTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}
}

void AAISpawnVolume::OnOverlapBegin(class AActor* OverlappedActor, class AActor* OtherActor)
{
	if (OtherActor && (OtherActor != this)) 
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Verbose, TEXT("AAISpawnVolume OnOverlapBegin %s, %s"), *GetNameSafe(OverlappedActor), *GetNameSafe(OtherActor));
		if (OtherActor->HasAuthority() && OtherActor->IsA(TriggerFilterClass))
		{
			if (bOnlyPlayerTrigger)
			{//避免bot也触发，导致刷怪较多
				ACharacter* TmpChar = Cast<ACharacter>(OtherActor);
				if (TmpChar)
				{
					AAIController* AC = Cast<AAIController>(TmpChar->GetController());
					if (nullptr == AC)
					{//排除掉AI和Bot
						DoSpawning();
					}
				}
			}
			else
			{
				DoSpawning();
			}
		}
	}
}

void AAISpawnVolume::OnOverlapEnd(class AActor* OverlappedActor, class AActor* OtherActor)
{
	if (OtherActor && (OtherActor != this)) {
		NEON_UE_LOG(this, LogNeonAISpawn, Verbose, TEXT("AAISpawnVolume OnOverlapEnd %s, %s"), *GetNameSafe(OverlappedActor), *GetNameSafe(OtherActor));
	}
}

void AAISpawnVolume::DoSpawning()
{
    if(bForceCloseVolume)
		return; // 可由配置开关控制
	GetWorld()->GetTimerManager().SetTimer(SpawnTimerHandle, FTimerDelegate::CreateUObject(this, &AAISpawnVolume::ChkSpawn), SpawnInterval, true);
}

void AAISpawnVolume::ChkSpawn()
{
	if (bSpawnTimerPaused)
	{
		return;
	}

	if (SpawnedCnt < SpawnCnt)
	{
		if (SpawnOne()) SpawnedCnt++;
	}
	else
	{
		GetWorld()->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}
}

bool AAISpawnVolume::SpawnOne()
{
	if (CheckVolumeAreaWorldPartitionLoaded && !IsVolumeAreaWorldPartitionLoaded())
	{
		return false;
	}

	if (AISpawnSubsystem == nullptr)
		AISpawnSubsystem = GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>();
	if (AISpawnSubsystem == nullptr)
		return false;

	FVector Loc = UKismetMathLibrary::RandomPointInBoundingBox(GetBounds().Origin, GetBounds().BoxExtent / 2);
	FRotator Rot = GetActorRotation();

	CurrentAIAssetTag = AIAssetTag;

	if (!CalcSpawnTransform(Loc, Rot))
	{
		static bool TmpLogWarning1 = true;
		if (TmpLogWarning1)
		{
			NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("AAISpawnVolume SpawnOne error, cannot find suitable spawn pos, volume pos(%s)"), *Loc.ToString());
			TmpLogWarning1 = false;
		}
		return false;
	}

	Loc = FloorOffset <= 0 ? Loc : Loc + FVector(0, 0, FloorOffset);
	FNeonAISpawnResult Result;
	if (bUseAIAssetTag)
	{// 采用配置
		if (!CurrentAIAssetTag.IsValid())
		{
			static bool TmpLogWarning2 = true;
			if (TmpLogWarning2)
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("UpdateSpawnType failed CurrentAIAssetTag is none, volume pos(%s)"), *Loc.ToString());
				TmpLogWarning2 = false;
			}
			return false;
		}
		Result = AISpawnSubsystem->SpawnAI(CurrentAIAssetTag, FTransform(Rot, Loc, FVector::OneVector), AISpawnType);
	}
	else if(PawnCls.Get() && CtrlCls.Get())
	{
		FNeonAISpawnParameters SpawnParameters;
		SpawnParameters.PawnClass = PawnCls.Get();
		SpawnParameters.RuntimeParameters.SpawnTransform = FTransform(Rot, Loc, FVector::OneVector);
		SpawnParameters.RuntimeParameters.SpawnType = AISpawnType;
		Result = AISpawnSubsystem->SpawnAI(SpawnParameters);
	}
	
	if (Result.SpawnSuccess)
	{
		ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
		if (AICharacter)
		{
			if (ChangeBornOnTheGround >= 0)
			{
				AICharacter->bBornOnTheGround = ChangeBornOnTheGround > 0;
			}
		}
	}
	return Result.SpawnSuccess;
}

bool AAISpawnVolume::CalcSpawnTransform(FVector& OutPos, FRotator& OutRot)
{
	if (CustomSpawnPoints.Num() > 0 && CustomNavPointsList.Num() == 0)
	{
		InitCustomNavPoints();
	}
	if (CustomNavPointsList.Num() > 0)
	{// 有预置点的话，按预置点生成
		uint32 RandIndex = CustomSpawnPointIndex;
		if (bRandCustomSpawnPoint)
		{
			RandIndex = FMath::RandRange(0, CustomNavPointsList.Num() - 1);
		}
		else
		{
			CustomSpawnPointIndex = (CustomSpawnPointIndex + 1) % CustomNavPointsList.Num();
		}
		OutPos = CustomNavPointsList[RandIndex].Location;
		OutRot = FRotator(CustomNavPointsList[RandIndex].Rotation);
		if(CustomNavPointsList[RandIndex].AIAssetTag.IsValid())//todo，为了给策划快速配置，这里先加一个Point Tag可以覆盖volume Tag的逻辑
			CurrentAIAssetTag = CustomNavPointsList[RandIndex].AIAssetTag;
		return true;
	}
	else
	{// 否则按随机生成
		OutPos = UKismetMathLibrary::RandomPointInBoundingBox(GetBounds().Origin, GetBounds().BoxExtent / 2);
		OutRot = FRotator(0.0f, FMath::RandRange(-180.0f, 180.0f), 0.0f);
		if(!bEnsureNavigable)
			return true; // 直接按随机位置去生成即可
		UWorld* CurWorld = GetWorld();
		if (CurWorld == nullptr)
			return false;
		UNavigationSystemBase* NavSys = CurWorld->GetNavigationSystem();
		if (NavSys == nullptr)
			return false;
		ANavigationData* NavData = Cast<ANavigationData>(NavSys->GetMainNavData());
		if (NavData == nullptr)
			return false;

		FNavLocation OutLocation;
		for (int i = 0; i < MaxTrySpawnTimeWhenFailed; ++i)
		{
			if (NavData->ProjectPoint(OutPos, OutLocation, FVector(100.0f, 100.0f, GetBounds().BoxExtent.Z), NULL))
			{
				OutPos = OutLocation.Location;
				return true;
			}
		}
	}
	return false;
}

void AAISpawnVolume::InitCustomNavPoints()
{
	CustomNavPointsList.Empty();
	for (int i = 0; i < CustomSpawnPoints.Num(); ++i)
	{
		if (!CustomSpawnPoints[i].IsNull())
		{
			auto NavPoint = CustomSpawnPoints[i].Get();
			if (NavPoint == nullptr)
				continue;
			
			CustomNavPointsList.Push(FAISpawnPointInfo(NavPoint->GetActorLocation(), NavPoint->GetActorQuat(), NavPoint->AIAssetTag));
		}
	}
}

void AAISpawnVolume::ConfigVariableOverload()
{
	if (ConfigMaxSpawnCnt >= 0)
	{
		if (SpawnCnt > ConfigMaxSpawnCnt)
		{
			SpawnCnt = ConfigMaxSpawnCnt;
		}
	}
}

bool AAISpawnVolume::IsVolumeAreaWorldPartitionLoaded()
{
	if(WorldPartitionAlreadyLoaded)
		return true;
	UWorldPartitionSubsystem* WorldPartitionSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UWorldPartitionSubsystem>() : nullptr;
	if (WorldPartitionSubsystem)
	{
		const EWorldPartitionRuntimeCellState QueryState = EWorldPartitionRuntimeCellState::Activated;
		TArray<FWorldPartitionStreamingQuerySource> QuerySources;
		FWorldPartitionStreamingQuerySource& QuerySource = QuerySources.Emplace_GetRef();
		QuerySource.bSpatialQuery = true;
		QuerySource.Location = GetActorLocation();
		QuerySource.Rotation = GetActorRotation();
		QuerySource.bUseGridLoadingRange = false;
		QuerySource.Radius = FMath::Max(GetBounds().BoxExtent.X, GetBounds().BoxExtent.Y);
		//QuerySource.Radius = 10000.f;
		QuerySource.bDataLayersOnly = false;
		WorldPartitionAlreadyLoaded = WorldPartitionSubsystem->IsStreamingCompleted(QueryState, QuerySources, /*bExactState*/ false);
		return WorldPartitionAlreadyLoaded;
	}
	return false;
}

void AAISpawnVolume::PauseSpawnTimer(bool bPause)
{
	if (HasAuthority())
	{
		bSpawnTimerPaused = bPause;

		if (SpawnTimerHandle.IsValid())
		{
			if (bPause)
			{
				GetWorld()->GetTimerManager().PauseTimer(SpawnTimerHandle);
			}
			else
			{
				GetWorld()->GetTimerManager().UnPauseTimer(SpawnTimerHandle);
			}
		}
	}
}