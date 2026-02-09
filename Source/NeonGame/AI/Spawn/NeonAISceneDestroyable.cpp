// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAISceneDestroyable.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
//#include "UnLua.h"
#include "GameFramework/GameplayMessageSubsystem.h"

#include "GameFramework/WorldSettings.h"
#include "Engine/DamageEvents.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "Tools/NeonLogSetting.h"

// Sets default values
ANeonAISceneDestroyable::ANeonAISceneDestroyable()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultsRootSceneComponent"));
	if (RootComponent)
	{
		RootComponent->SetMobility(EComponentMobility::Movable);
	}
	PrimitiveComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrimitiveComponent"));
	PrimitiveComponent->SetupAttachment(RootComponent);

	//SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));

	//SphereComponent->SetupAttachment(RootComponent);
	// 设置碰撞响应
	PrimitiveComponent->SetCollisionProfileName(TEXT("LyraPawnMesh"));

	// 绑定碰撞事件
	PrimitiveComponent->OnComponentBeginOverlap.AddDynamic(this, &ANeonAISceneDestroyable::OnBeginOverlap);
	PrimitiveComponent->OnComponentEndOverlap.AddDynamic(this, &ANeonAISceneDestroyable::OnEndOverlap);
}

// Called when the game starts or when spawned
void ANeonAISceneDestroyable::BeginPlay()
{
	Super::BeginPlay();

	HealthNow = Health;
}

// 事件处理函数
void ANeonAISceneDestroyable::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 处理碰撞开始，类似 Touch 事件
	NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("Actor Touched"));

	TakeDamage(50, FDamageEvent(), nullptr, this);
}

void ANeonAISceneDestroyable::OnEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	// 处理碰撞结束，类似 UnTouch 事件
	NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("Actor UnTouched"));
}

void ANeonAISceneDestroyable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 复制 bRepNotifyDestroyed
	FDoRepLifetimeParams Params;
	Params.Condition = COND_SimulatedOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonAISceneDestroyable, bRepNotifyDestroyed, Params);
}

// Called every frame
void ANeonAISceneDestroyable::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

float ANeonAISceneDestroyable::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	//float LocalDamage = 0;
	//if (HasAuthority())
	//{
	//	LocalDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	//	if (HealthNow >= 0)
	//	{
	//		HealthNow -= LocalDamage;
	//		if (HealthNow < 0)
	//		{
	//			NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("ANeonAISceneDestroyable::TakeDamage DamageAmount=%f"), DamageAmount);
	//			SetExplosion(true);
	//			//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "KillMonster2", DamageContext, this);
	//		}
	//	}
	//}
	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

FNeonDamageResult ANeonAISceneDestroyable::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result = K2_OnReceiveDamage(DamageContext);
	return Result;
}

FNeonDamageResult ANeonAISceneDestroyable::K2_OnReceiveDamage_Implementation(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result;
	if (HasAuthority() && HealthNow >= 0)
	{
		//只有打到这个才算真的打中，其他挂载组件不算
		if (DamageContext.DamageHitResult.Component == PrimitiveComponent)
		{
			HealthNow -= DamageContext.Damage;
			Result.ActualDamage = DamageContext.Damage;
			if (HealthNow < 0)
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("ANeonAISceneDestroyable::ReceiveDamage DamageContext=%s"), *DamageContext.ToString());
				Result.bWasFatal = true;
				SetExplosion(true);
				//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "KillMonster2", DamageContext, this);
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
				FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.KillSceneDestroyable"));
				FLyraLocationActorBaseParam ParamData;
				ParamData.DamageContext = DamageContext;
				ParamData.Target = this;
				MessageSubsystem.BroadcastMessage(MyTag, ParamData);

			}
		}
	}
	return Result;
}

void ANeonAISceneDestroyable::SetExplosion(bool bIsTrue)
{
	K2_OnSetExplosion_Implementation(bIsTrue);
}

void ANeonAISceneDestroyable::K2_OnSetExplosion_Implementation(bool bIsTrue)
{
	if (HasAuthority())
	{
		bRepNotifyDestroyed = bIsTrue;
		if (!bIsTrue)
		{
			HealthNow = Health;
		}
		if (ExplosionCall.IsBound())
		{
			ExplosionCall.Broadcast(bIsTrue);
		}
		if (bDestroyAfterExplosion)
		{
			Destroy();
		}
		else
		{
			OnDestroyed.Broadcast(this);
			if (!IsNetMode(NM_DedicatedServer))
			{
				OnRep_RepNotifyDestroyed();
			}
		}
	}
}

void ANeonAISceneDestroyable::Destroyed()
{
	if (HasActorBegunPlay())
	{
		if (!IsNetMode(NM_DedicatedServer))
		{
			OnRep_RepNotifyDestroyed();
		}
	}
	Super::Destroyed();
}

bool ANeonAISceneDestroyable::IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName)
{
	return K2_IsBodyPartCanBePenetrate(HitLevel, BoneName);
}

bool ANeonAISceneDestroyable::K2_IsBodyPartCanBePenetrate_Implementation(int32 HitLevel, const FName& BoneName)
{
	return true;
}

void ANeonAISceneDestroyable::OnRep_RepNotifyDestroyed()
{
	NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("ANeonAISceneDestroyable OnRep_RepNotifyDestroyed Object="), *this->GetActorNameOrLabel());
	SpawnNiagaraEffect();
	OnDestroyed.Broadcast(this);
	if (ExplosionCall.IsBound())
	{
		ExplosionCall.Broadcast(bRepNotifyDestroyed);
	}
}

void ANeonAISceneDestroyable::SpawnNiagaraEffect()
{
	if (!HasActorBegunPlay())
	{
		return;
	}
	if (PrimitiveComponent)
	{
		PrimitiveComponent->SetVisibility(!bRepNotifyDestroyed);
	}
	if (FX_Explosion)
	{
		// 获取当前 Actor 的位置和旋转
		FVector SpawnLocation = GetActorLocation();
		FRotator SpawnRotation = GetActorRotation();

		// 生成 Niagara Actor
		ANiagaraActor* NiagaraActor = GetWorld()->SpawnActor<ANiagaraActor>(ANiagaraActor::StaticClass(), SpawnLocation, SpawnRotation);

		if (NiagaraActor)
		{
			// 获取 NiagaraComponent
			UNiagaraComponent* NiagaraComponent = NiagaraActor->GetNiagaraComponent();
			if (NiagaraComponent)
			{
				// 设置 Niagara 系统（如果需要）
				NiagaraComponent->SetAsset(FX_Explosion);
			}
		}
	}
}