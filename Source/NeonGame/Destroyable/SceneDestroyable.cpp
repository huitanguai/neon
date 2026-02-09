// Fill out your copyright notice in the Description page of Project Settings.


#include "Destroyable/SceneDestroyable.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/DamageEvents.h"
#include "Net/UnrealNetwork.h"
#include "Runtime/Engine/Classes/Engine/World.h"
#include "Runtime/Engine/Public/TimerManager.h"
#include "NiagaraFunctionLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

ASceneDestroyable::ASceneDestroyable()
{
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultsRootSceneComponent"));

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>("StaticMesh");
	if (StaticMesh)
	{
		StaticMesh->SetupAttachment(RootComponent);
		StaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		StaticMesh->SetCollisionProfileName(TEXT("Destructible"));
		StaticMesh->SetGenerateOverlapEvents(false);
	}

	NiagaraAttachPoint = CreateDefaultSubobject<USceneComponent>("NiagaraAttach");
	if (NiagaraAttachPoint)
	{
		NiagaraAttachPoint->SetupAttachment(RootComponent);
	}

	// StaticMesh->SetMobility(EComponentMobility::Movable);
}

void ASceneDestroyable::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(false);
	CurHP = MaxHP;
	CurDestroyableState = EDestroyableState::DestroyableState_Active;
}

void ASceneDestroyable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (!GetWorld()) return;
	if (DeleteSelfTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(DeleteSelfTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}


void ASceneDestroyable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Only needed if clients must know HP/state
	// DOREPLIFETIME(ASceneDestroyable, CurHP);
	// DOREPLIFETIME(ASceneDestroyable, CurDestroyableState);
}


FNeonDamageResult ASceneDestroyable::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	// 获取伤害来源
	// 获取对破坏物伤害和等级
	// 判断破坏物血量，由破坏物体生成Field
	// 目前一共3类伤害来源
	// 常规武器：DamageContext.DamageCausersAddtional 可以拿到； 
	// 手雷伤害，核爆伤害  （火箭筒算手雷伤害，但是可以拿到DamageCausersAddtional)
	// 技能伤害
	FNeonDamageResult Result;
	if (!HasAuthority())
		return Result;

	float Damage = 0.f;
	int32 Level = 0;

	if (!ExtractSceneDamage(DamageContext, Damage, Level))
		return Result;

	if (Level < SceneDestroyableLevel)
		return Result;

	if (CurDestroyableState != DestroyableState_Active)
		return Result;
	
	switch (CurDestroyableState)
	{
		
		case EDestroyableState::DestroyableState_Active:
		{
			if (CurHP - Damage < 0)
			{
				FVector Center, Extents;
				GetActorBounds(false, Center, Extents);

				const FHitResult& Hit = DamageContext.DamageHitResult;

				FVector DirCenter;
				FVector DirNormal = FVector::Zero();
				
				// 临时代码
				if (Hit.ImpactPoint.IsNearlyZero())
				{
					DirCenter = (Hit.TraceEnd - Hit.TraceStart).GetSafeNormal();
				}
				else
				{
					DirNormal = Hit.ImpactPoint - Hit.TraceStart;
					DirCenter = (Center - Hit.TraceStart).GetSafeNormal();
				}

				FVector Dir = (DirNormal * NormalWeight + DirCenter * CenterWeight).GetSafeNormal();

				HandleDestruction(Dir, DamageContext.CommonDamageInfo.SceneDestroyableMagnitude);

				Result.ActualDamage = CurHP - Damage;
				CurHP = 0;
			}
			else
			{
				CurHP -= Damage;
				Result.ActualDamage = Damage;
			}

			// UE_LOG(LogTemp, Log, TEXT("ASceneDestroyable::ReceiveDamage NetModeServer: [%d] [%s] CurHp: %f DamageLevel %d Damage"), IsNetMode(NM_Client)? 0: 1,*GetName(), CurHP, DamageSceneDestroyableLevel, DamageSceneDestroyableDamage);
			break;
		}
			
		default:
		{
			break;
		}
	}
	return Result;
}

bool ASceneDestroyable::ExtractSceneDamage(const FNeonDamageContext& Ctx, float& OutDamage, int32& OutLevel) const
{
    OutDamage = Ctx.CommonDamageInfo.SceneDestroyableDamage;
    OutLevel  = Ctx.CommonDamageInfo.SceneDestroyableLevel;
    return OutDamage > 0.f;
}

void ASceneDestroyable::GenerateMasterField(FVector SpawnLocation, FRotator SpawnRotation, float Magnitude, float Scale)
{
	// 这里是生成MasterField
	// 服务器生成，同步到各个客户端
	// 破坏物再去监听 被破坏的事件，触发自动销毁/隐藏
	K2_OnGenerateMasterField(SpawnLocation, SpawnRotation, Magnitude, Scale);
	// UE_LOG(LogTemp, Log, TEXT("ASceneDestroyable::GenerateMasterField [%s] "), *GetName())
}

void ASceneDestroyable::MulticastPlayEffect_Implementation(FVector Direction, float Impulse)
{
	if (GetNetMode() != NM_DedicatedServer && DestructionEffect)
	{
		FVector Center;
		FVector Extents;
		GetActorBounds(false, Center, Extents);
		auto NiagaraComp = UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(DestructionEffect, NiagaraAttachPoint, NAME_None, NiagaraLifeTime, NiagaraDelayReleaseTime);
		if (NiagaraComp)
		{
			NiagaraComp->SetVectorParameter("Vel_Dir", Direction);
			NiagaraComp->SetFloatParameter("Vel_Strength", NiagaraStrengthMultiplier * Impulse);
			NiagaraComp->SetFloatParameter("Vel_ConeAngle", NiagaraConeAngle);
			NiagaraComp->SetFloatParameter("Scale_Mesh_Size", NiagaraScale);
		}
	}
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	// 服务器会销毁
}

void ASceneDestroyable::OnChaosBreakEvent(const FChaosBreakEvent& BreakEvent)
{
	// UE_LOG(LogTemp, Log, TEXT("ASceneDestroyable::OnChaosBreakEvent [%s] "), *GetName());
}

void ASceneDestroyable::BeginDeleteHandler()
{
	UWorld* GameWorld = GetWorld();
	if (!GameWorld) return;
	GameWorld->GetTimerManager().SetTimer(DeleteSelfTimerHandle, this, &ASceneDestroyable::DeleteSelf, TimeToDelete, false);
}

void ASceneDestroyable::DeleteSelf()
{
	UE_LOG(LogTemp, Log, TEXT("ASceneDestroyable::DeleteSelf [%s] "), *GetName());
	Destroy();
}

void ASceneDestroyable::OnBeginOverlap(ANeonAICharacter* OverlapeAICharacter, float SceneDestroyableMagnitude)
{
	// UE_LOG(LogTemp, Log, TEXT("ASceneDestroyable::OnBeginOverlap [%s] "), *OverlapeAICharacter->GetName());
	const float CurrentTimeStamp = GetWorld()->GetTimeSeconds();
	if (CurrentTimeStamp - LastOverLapTime < OverlapTimeStep)
	{
		return;
	}
	LastOverLapTime = CurrentTimeStamp;
	// UNeonAIVolumeComponent::OnBeginOverlap这里已经判断过 破坏等级了， 这里 直接生成masterfile
	FVector Location = GetActorLocation();
	CurDestroyableState = EDestroyableState::DestroyableState_Exploding;
	GenerateMasterField(Location, FRotator(ForceInit), SceneDestroyableMagnitude, 1.0);
}

void ASceneDestroyable::SetDestroyableState(EDestroyableState NewState)
{
	if (CurDestroyableState == NewState) { return; }
	CurDestroyableState = NewState;
}

void ASceneDestroyable::HandleDestruction(const FVector& Direction, float Impulse)
{
    SetDestroyableState(EDestroyableState::DestroyableState_Exploding);

    MulticastPlayEffect(Direction, Impulse);
    // K2_OnGenerateMasterField(GetActorLocation(), GetActorRotation(), 1.0f, 1.0f);

    OnServerDestroyed();
    BeginDeleteHandler();
}
