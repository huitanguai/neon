#include "NeonAITurretBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "DataRegistrySubsystem.h"
#include "DrawDebugHelpers.h"
#include "LyraGameplayTags.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Component/NeonAIPerceptionStimuliSourceComponent.h"
#include "AI/Component/NeonAIWeaponStateComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Equipment/NeonExplosionSystemStatics.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Equipment/Projectile/Data/ProjectileHitInfoData.h"
#include "Item/ItemData.h"
#include "Net/UnrealNetwork.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonRocketDataAsset.h"
#include "Tools/NeonLogSetting.h"

ANeonAITurretBase::ANeonAITurretBase(const FObjectInitializer& ObjectInitializer)
{
	WeaponStateComponent = CreateDefaultSubobject<UNeonAIWeaponStateComponent>("WeaponStateComponent");

	EquipmentBaseBarComponent = ULyraQuickBarComponent::StaticClass();
	EquipmentManagerComponent = CreateDefaultSubobject<ULyraEquipmentManagerComponent>("EquipmentManagerComponent");
	NeonProjectileComponent = CreateDefaultSubobject<UNeonProjectileComponent>("NeonProjectileComponent");
	PerceptionStimuliSourceComponent = CreateDefaultSubobject<UNeonAIPerceptionStimuliSourceComponent>(TEXT("PerceptionStimuliSourceComponent"));
	EquipmentManagerComponent->SetIsReplicated(true);
	DestroyedMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("DestroyedMeshComponent");
	if (GetCapsuleComponent())
	{
		DestroyedMeshComponent->SetupAttachment(GetCapsuleComponent());
		DestroyedMeshComponent->SetVisibility(false);
	}

	
}


void ANeonAITurretBase::Tick(float DeltaTime)
{
	//Super::Tick(DeltaTime);
	//隐藏枪
	TryHideGun();
	if(!bIsActive)
	{
		return;
	}
	if (bIsDead)
	{
		return;
	}
	WeaponStateComponent->SetShootRotator(CurRotator);
	if (HasAuthority())
	{
		ServerTick(DeltaTime);
	}
	else
	{
		SimulateTick(DeltaTime);
	}
}

void ANeonAITurretBase::BeginPlay()
{
	Super::BeginPlay();
	//ClampProjectilePitchAngleRange();
	//获取开火间隔
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponStateComponent->GetActiveEquipItemInstance());
		if (!ShootWeaponInstance) return;

		UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
		if (!ShootWeaponDataAsset) return;
		FireInterval = ShootWeaponDataAsset->FireInterVal;
		//获取武器类型
		if (UNeonRocketDataAsset* RocketDataAsset = Cast<UNeonRocketDataAsset>(ShootWeaponInstance))
		{
			WeaponType = EShootWeaponType::Projectile;
		}
	}
	TryHideGun();
	SetTurretActive(bIsActive);
	if (DestroyedMeshComponent)
	{
		DestroyedMeshComponent->SetVisibility(false);
	}


	//绑定蒙太奇委托
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
		if (!AnimInstance)
		{
			return;
		}
		if (!TurretDataAsset)
		{
			return;
		}
		// 使用 BindUObject，而不是 BindLambda
		if (TurretDataAsset->StockpileMontage)
		{
			FOnMontageEnded MontageStockpileEndedDelegate;
			MontageStockpileEndedDelegate.BindUObject(this, &ANeonAITurretBase::OnStockpileMontageEnded);
			AnimInstance->Montage_SetEndDelegate(MontageStockpileEndedDelegate, TurretDataAsset->StockpileMontage);
		}
		if (TurretDataAsset->ReloadMontage)
		{	
			FOnMontageEnded MontageReloadEndedDelegate;
			MontageReloadEndedDelegate.BindUObject(this, &ANeonAITurretBase::OnReloadMontageEnded);
			AnimInstance->Montage_SetEndDelegate(MontageReloadEndedDelegate, TurretDataAsset->ReloadMontage);
		}
	}
}

void ANeonAITurretBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsActive, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsDead, SharedParams);
}

bool ANeonAITurretBase::CanWeaponReceiveHitNotify()
{
	if (!TurretDataAsset)
	{
		return false;
	}
	if (TurretDataAsset->bCanWeaponBroadcastHitNotify)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void ANeonAITurretBase::OnStockpileMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (IsValid(this)) 
	{
		this->TurretFire();
	}
}

void ANeonAITurretBase::OnReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (IsValid(this))
	{
		bIsReloading = false;
	}
}

void ANeonAITurretBase::OnDeathStarted(AActor* OwningActor, float TimeLeft)
{
	//if (!bIsAlive)
	//{
		//return;
	//}
	//bIsAlive = false;

	//炮台业务逻辑
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		SetTurretActive(false);
		bIsDead = true;
		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonAITurretBase, bIsDead, this);

		ChangeDestroyMesh(bIsDead);
	}
	
	OnCharacterDeath.Broadcast(this);

	// 死亡时，注销所有感知源
	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<
		UAIPerceptionStimuliSourceComponent>())
	{
		StimuliSourceComponent->UnregisterFromPerceptionSystem();
	}
	
	//清除绑定
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
		if (!AnimInstance)
		{
			return;
		}
		if (!TurretDataAsset)
		{
			return;
		}
		// 使用 BindUObject，而不是 BindLambda
		if (TurretDataAsset->StockpileMontage)
		{
			FOnMontageEnded MontageStockpileEndedDelegate;
			AnimInstance->Montage_SetEndDelegate(MontageStockpileEndedDelegate, TurretDataAsset->StockpileMontage);
		}
		if (TurretDataAsset->ReloadMontage)
		{	
			FOnMontageEnded MontageReloadEndedDelegate;
			AnimInstance->Montage_SetEndDelegate(MontageReloadEndedDelegate, TurretDataAsset->ReloadMontage);
		}
	}
	
	// TODO: Controller也纳入ActorPooling管理
	{
		// 死亡时直接解绑角色与控制器之间的关系并销毁
		DetachFromControllerPendingDestroy();
	}
	StartDeathCountdown = true;
	DeathCountdownDuration = TimeLeft;
	DeathCountdownCount = 0.0f;

	// if (GetLocalRole() == ROLE_SimulatedProxy)
	// {// 客户端死亡时立即进入到ClientOnly对象
	// 	IsClientOnlyObject = true;
	// }
	
	NEON_UE_LOG(this, LogNeonAIActor, Log,
	       TEXT("[DamageCalculation] %s OnDeathStarted Enter, StartDeathCountdown:%d, DeathCountdownDuration:%.2f"),
	       *GetName(), StartDeathCountdown, DeathCountdownDuration);
	NEON_UE_LOG(this, LogNeonAIActor, Warning, TEXT("OnDeathStarted"));
}

void ANeonAITurretBase::ServerTick(float DeltaTime)
{
	//是否蓄力、是否在延迟准备开火
	UWorld* World = GetWorld();
	if (World && !bIsInStockpile)
	{
		if (!World->GetTimerManager().IsTimerActive(FireDelayTimerHandle))
		{
			SwitchTarget();

		}
	}
	if (WeaponStateComponent && WeaponStateComponent->Target)
	{
		WeaponStateComponent->TargetPosition = WeaponStateComponent->Target->GetActorLocation();
	}

		
	FRotator TargetRotator = MakeTargetRotator();
	//射击角度内
	bool bIsInFireRange = CurRotatorToTarget(TargetRotator,DeltaTime);

	
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(	WeaponStateComponent->GetActiveEquipItemInstance());
	if (!IsValid(ShootWeaponInstance))
	{
		NEON_UE_LOG(this, LogNeonAIWeapon,Warning, TEXT("Turret %s Without ShootWeaponInstance "),*GetName());
		return;
	}

	if (!IsValid(GetAbilitySystemComponent()))
	{
		NEON_UE_LOG(this, LogNeonAIWeapon,Warning, TEXT("Turret %s Without AbilitySystemComponent"),*GetName());
		return;
	}
	if (ShootWeaponInstance->CheckNeedReload())
	{
		OnReload();
		FGameplayEventData EventData;
		EventData.EventTag = FGameplayTag::RequestGameplayTag(FName("AbilityTag.AI.Action.Skill.Active.FriendlyAI.Reload"));
		EventData.Instigator = this; 
		GetAbilitySystemComponent()->HandleGameplayEvent(EventData.EventTag, &EventData);
	}
	else
	{
		if (!bCanFire)
		{
			return;
		}
		if (bIsInStockpile)
		{
			return;
		}
		if (!IsValid(WeaponStateComponent))
		{
			return;
		}
		FNeonAIShootTargetInfo TargetInfo = WeaponStateComponent->GetShootTargetInfo();

		if (!IsValid(GetMesh()))
		{
			NEON_UE_LOG(GetOwner(), LogNeonAIWeapon,Warning, TEXT("Turret %s Without Mesh"),*GetName());
			return;
		}
		if (!TargetInfo.ShootTarget.Get())
		{
			return;
		}

		float Distance2Target = (TargetInfo.ShootTargetLocation - GetActorLocation()).Length();

		if (!IsValid(GetTurretDataAsset()))
		{
			NEON_UE_LOG(this, LogNeonAIWeapon, Warning, TEXT("Turret %s Without DataAsset"),*GetName());
		}
		//在射击范围内
		bool bIsInShootDistance = GetTurretDataAsset()->MaxShootDistance > Distance2Target &&
			GetTurretDataAsset()->MinShootDistance < Distance2Target;


		if (bIsInFireRange && bIsInShootDistance && !bIsReloading && CheckNotCollisionToTarget())
		{
			if (TurretDataAsset->bIsDelayFireOrStockpile)
			{
				if (!GetWorld()->GetTimerManager().IsTimerActive(FireDelayTimerHandle))
				{
					GetWorld()->GetTimerManager().SetTimer(FireDelayTimerHandle,
					                                       [this]()
					                                       {
					                                       		//bIsDelayingFire = false;
						                                       if (TurretDataAsset->bIsStockpile)
						                                       {
							                                       StartStockpile();
						                                       }
						                                       else
						                                       {
							                                       TurretFire();
						                                       }
					                                       },
					                                       TurretDataAsset->DelayFireOrStockpileTime,
					                                       false
					);
				}
			}
			else
			{
				if (TurretDataAsset->bIsStockpile)
				{
					StartStockpile();
				}
				else
				{
					TurretFire();
				}
			}
		}
	}
}

void ANeonAITurretBase::TurretFire()
{
	//蓄力相关
	if (bIsInStockpile)
	{
		bIsInStockpile = false;
	}
	//开完火禁止开火cd，然后在允许开火.
	bCanFire = false;
	GetWorld()->GetTimerManager().SetTimer(FireIntervalTimerHandle,
	                                       [this]()
	                                       {
		                                       if (IsValid(this))
		                                       {
			                                       bCanFire = true;
		                                       }
	                                       },
	                                       FireInterval,
	                                       false
	);


	//常规开火
	if (!IsValid(TurretDataAsset))
	{
		return;
	}
	OnFire();
	FGameplayEventData EventData;
	EventData.EventTag = FGameplayTag::RequestGameplayTag(FName("AbilityTag.AI.Action.Skill.Active.FriendlyAI.Fire"));
	EventData.Instigator = this;
	if (GetAbilitySystemComponent())
	{
		GetAbilitySystemComponent()->HandleGameplayEvent(EventData.EventTag, &EventData);
	}

	//开火击飞周围生物效果
	
	//UNeonExplosionSystemStatics::ApplyExplosionDamage(this, this, Target,  Hit, ExplosionParams, FinalRatio);
	if (TurretDataAsset->bIsExplodeWhenFire)
	{
		ExplodeRound();
	}
	//清除计时器
	if (StockpileTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(StockpileTimerHandle);
	}

}

void ANeonAITurretBase::ExplodeRound()
{
	if (!TurretDataAsset)
	{
		return;
	}

	//击飞目标
	FNeonExplosionParams& ExplosionParams = TurretDataAsset->TurretFireExplosionParams;
	TArray<AActor*> PotentialTargets;
	TArray<AActor*> IgnoreTargets;
	IgnoreTargets.Add(this);
	UNeonExplosionSystemStatics::GetTargetsInExplosionRange(this, GetActorLocation(),
	                                                        ExplosionParams,
	                                                        PotentialTargets, IgnoreTargets);
	if (PotentialTargets.IsEmpty()) return;

	TArray<AActor*> IgnoreActors(PotentialTargets);
	for (AActor* Target : PotentialTargets)
	{
		if (!IsValid(Target)) continue;


		bool bAdd = false;
		FHitResult OutHitResult;
		// if (Target->IsA<ASceneDestroyable>())
		// {
		// 	bAdd = true;
		// }
		// else
		bool bHasLineOfSight = UNeonExplosionSystemStatics::CheckLineOfSight(
			this, GetActorLocation(), Target, ExplosionParams, OutHitResult, IgnoreActors, true);
		bAdd = bHasLineOfSight;
		if (!bHasLineOfSight)
		{
			TArray<FVector> ExtraPoints = UNeonExplosionSystemStatics::GetTargetAdditionalHitPoints(
				this, Target);
			bAdd = UNeonExplosionSystemStatics::CheckAdditionalHitPoints(
				this, GetActorLocation(), ExtraPoints, IgnoreActors, Target, OutHitResult,
				true);
		}
		if (!bAdd) continue;

		float FinalRatio = 1.f;
		//稍微特殊处理，用原先的击中位置，对导致传到客户端时会又延迟，导导致移动后出问题
		OutHitResult.Location = GetActorLocation();
		// if (TargetInfo.DistanceFromCenter <= ExplosionParams.ImpulseRadius)
		// {
		// 	FinalRatio = UNeonExplosionSystemStatics::CalculateRatio(
		// 		TargetInfo.DistanceFromCenter, ExplosionParams);
		// }
		UNeonExplosionSystemStatics::ApplyExplosionDamage(this, this, Target, OutHitResult, ExplosionParams,
		                                                  FinalRatio);
	}
}

void ANeonAITurretBase::StartStockpile_Implementation()
{
	if (bIsInStockpile)
	{
		return;
	}
	if (!IsValid(TurretDataAsset))
	{
		return;
	}
	bIsInStockpile = true;
	NEON_UE_LOG(this, LogNeonAIWeapon, Display, TEXT("Turret %s start stockpile "), *GetName());

	if (!GetMesh())
	{
		return;
	}
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	// if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	// {
	// 				
	// }
	if (AnimInstance && TurretDataAsset->StockpileMontage != nullptr)
	{
		float StockpilePlayRate = TurretDataAsset->StockpileMontage->GetPlayLength() / TurretDataAsset->
			StockpileTime;

		AnimInstance->Montage_Play(TurretDataAsset->StockpileMontage, StockpilePlayRate);
	}
	//保底
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		GetWorld()->GetTimerManager().SetTimer(StockpileTimerHandle,
		                                       [this]()
		                                       {
			                                       this->TurretFire();
		                                       },
		                                       TurretDataAsset->StockpileTime + 0.02f,
		                                       false
		);
	}
}

void ANeonAITurretBase::OnFire_Implementation()
{
	if (!IsValid(TurretDataAsset))
	{
		return;
	}

	//SetWeaponFireOffset();
	
	bIsInStockpile = false;
	//底座特效
	if (IsValid(TurretDataAsset->NeonFireTurretBaseFX))
	{
		UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
			this,
			TurretDataAsset->NeonFireTurretBaseFX,
			GetActorLocation() + TurretDataAsset->NeonFireTurretBaseFXOffset,
			FRotator(0,CurRotator.Yaw,0) + TurretDataAsset->NeonFireTurretBaseFXRotator,
			TurretDataAsset->NeonFireTurretBaseFXLifeTime);

	}
	if (IsValid(TurretDataAsset->NeonFireTurretBodyFX))
	{
		//const FRotator FinalEffectRotation = FRotator(0, CurRotator.Yaw + GetActorRotation().Yaw, 0) ;
		

		// UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
		// 	this,
		// 	TurretDataAsset->NeonFireTurretBodyFX,
		// 	GetActorLocation() + FinalEffectRotation.RotateVector(TurretDataAsset->NeonFireTurretBodyFXOffset), 
		// 	FinalEffectRotation+ TurretDataAsset->NeonFireTurretBodyFXRotator, 
		// 	TurretDataAsset->NeonFireTurretBodyFXLifeTime);

		UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(
	TurretDataAsset->NeonFireTurretBodyFX,
	GetMesh(),
	FName("root"),
	TurretDataAsset->NeonFireTurretBodyFXLifeTime,
	0.1f,
	TurretDataAsset->NeonFireTurretBodyFXOffset,
	TurretDataAsset->NeonFireTurretBodyFXRotator
	);
	}
	if (!GetMesh())
	{
		return;
	}
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Play(TurretDataAsset->FireMontage);
	}

	if (TurretDataAsset->bIsCameraShakeWhenFire)
	{
		PlayCameraShake();
	}
}

void ANeonAITurretBase::OnReload_Implementation()
{
	if(bIsReloading)
	{
		return;
	}
	if (!IsValid(TurretDataAsset))
	{
		return;
	}
	if (!GetMesh())
	{
		return;
	}
	bIsReloading = true;
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		float ReloadOnceTime = 1.0f;
		if (TurretDataAsset->ReloadMontage)
		{
			AnimInstance->Montage_Play(TurretDataAsset->ReloadMontage);
			ReloadOnceTime = TurretDataAsset->ReloadMontage->GetPlayLength();
		}

		GetWorld()->GetTimerManager().SetTimer(ReloadTimerHandle,
		                                       [this]()
		                                       {
			                                       bIsReloading = false;
		                                       },
		                                       ReloadOnceTime + 0.02f,
		                                       false
		);
	}
}


void ANeonAITurretBase::TryHideGun()
{
	if (bIsHideGun){
	return;
	}
	if (!IsValid( WeaponStateComponent))
	{
		return;
	}
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponStateComponent->GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return;
	if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(ShootWeaponInstance->GetShowActor()))
	{
		if (ShootWeaponActor->ShowSkeletalMesh)
		{
			ShootWeaponActor->ShowSkeletalMesh->SetVisibility(false);	
			bIsHideGun = true;
		}
	}
}

void ANeonAITurretBase::ChangeDestroyMesh(bool bIsDestroy)
{
	if (GetMesh())
	{
		GetMesh()->SetVisibility(!bIsDestroy);
	}
	if (DestroyedMeshComponent)
	{
		DestroyedMeshComponent->SetVisibility(bIsDestroy);
		DestroyedMeshComponent->SetRelativeRotation(FRotator(0, CurRotator.Yaw -90, 0));
	}
}

void ANeonAITurretBase::PlayCameraShake()
{
	if (!IsValid(TurretDataAsset))
	{
		return;
	}
	ALyraPlayerController* PlayerController = Cast<ALyraPlayerController>(UGameplayStatics::GetPlayerController(this,0));
	if (!IsValid(PlayerController)||!IsValid(PlayerController->PlayerCameraManager))
	{
		return;
	}
	ACharacter* Character = PlayerController->GetCharacter();
	if (!IsValid(Character))
	{
		return;
	}
	float Distance = (Character->GetActorLocation() - GetActorLocation()).Length();
	if (Distance > TurretDataAsset->TurretFireCameraShakeMaxDistance)
	{
		return;
	}

	PlayerController->PlayerCameraManager->StartCameraShake(TurretDataAsset->TurretFireCameraShake,TurretDataAsset->TurretFireCameraShakeScale);
	
}

void ANeonAITurretBase::SetWeaponFireOffset()
{
	if (!TurretDataAsset)
	{
		return;
	}
	FVector InRotateBaseOffset = FVector::ZeroVector;
	FVector InRotateResultOffset = FVector::ZeroVector;

	if (GetMesh())
	{
		InRotateBaseOffset = GetMesh()->GetBoneLocation(TurretDataAsset->PitchBoneName);
		InRotateResultOffset = GetMesh()->GetSocketLocation(TurretDataAsset->WeaponSocketName);
		InRotateResultOffset -= InRotateBaseOffset;
		InRotateBaseOffset -= GetActorLocation();
	}
	
	InRotateBaseOffset+=TurretDataAsset->ShootOffset2BasePose;
	
	WeaponStateComponent->SetOffsetValue(InRotateBaseOffset,InRotateResultOffset);
}

void ANeonAITurretBase::SimulateTick(float DeltaTime)
{
	FRotator TargetRotator = MakeTargetRotator();
	CurRotatorToTarget(TargetRotator,DeltaTime);


}

void ANeonAITurretBase::SwitchTarget()
{
	if (!bCanSwitchTarget)
	{
		if (!WeaponStateComponent)
		{
			return;
		}
		if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(WeaponStateComponent->Target))
		{
			if (CharacterBase->IsAlive())
				return;
		}
		//NEON_UE_LOG(this, LogNeonAIWeapon, Warning, TEXT("SwitchTarget Cooldown!"));
	}
	if (!GetController())
	{
		return;
	}
	ANeonAIController* AIController = Cast<ANeonAIController>(GetController());
	if (!IsValid(AIController))
	{
		return;
	}
	if (!AIController->GetAIHatredComponent())
	{
		return;
	}
	FNeonAIResultTargetInfo HatredResult = AIController->GetAIHatredComponent()->GetHighestHatredScoreTarget();
	if (WeaponStateComponent->Target == HatredResult.TargetActor)
	{
		return;
	}
	if (!TurretDataAsset)
	{
		return;
	}
	WeaponStateComponent->Target = HatredResult.TargetActor;
	//仇恨目标不存在时，把攻击目标也设为空，但是不开始切敌人的CD
	if (!HatredResult.TargetActor)
	{
		NEON_UE_LOG(this, LogNeonAIWeapon, Warning, TEXT("[%s]newTargetActor: NULL (Component or Target is invalid)"),*GetName());
		return;

	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIActor, Warning, TEXT("[%s] Current Target: %s"), 
			*GetName(),
			*GetNameSafe(WeaponStateComponent->Target));
	}
	bCanSwitchTarget = false;
	GetWorld()->GetTimerManager().SetTimer(TargetSwitchTimerHandle,
	                                       [this]()
	                                       {
		                                       bCanSwitchTarget = true;
	                                       },
	                                       TurretDataAsset->MinChangeTargetTime,
	                                       false
	);
}

UNeonTurretDataAsset* ANeonAITurretBase::GetTurretDataAsset() const
{
	return TurretDataAsset.Get();
}
void ANeonAITurretBase::SetTurretActive(bool InIsActive)
{
	bIsActive = InIsActive;
	MARK_PROPERTY_DIRTY_FROM_NAME(ANeonAITurretBase, bIsActive, this);

	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<UAIPerceptionStimuliSourceComponent>())
	{
		if (bIsActive && !bIsDead)
		{
			StimuliSourceComponent->RegisterWithPerceptionSystem();
		}
		else
		{
			StimuliSourceComponent->UnregisterFromPerceptionSystem();
		}
	}
}
FNeonDamageResult ANeonAITurretBase::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	if (bIsActive)
	{
		return Super::ReceiveDamage(DamageContext);
	}else{
		return FNeonDamageResult();
	}
}
void ANeonAITurretBase::ApplyDataAsset(UNeonTurretDataAsset* NewTurretDataAsset)
{
	if (!NewTurretDataAsset)
	{
		NEON_UE_LOG(this, LogNeonAIWeapon, Warning, TEXT("TurretApplyDataAsset: null"));
		return;
	}
	TurretDataAsset = NewTurretDataAsset;
	if (!IsValid(WeaponStateComponent))
	{
		return;
	}
	WeaponStateComponent->SetFireConfig(TurretDataAsset->DefaultFireConfig);
	WeaponStateComponent->SetProjectileMode(TurretDataAsset->CalculateProjectileMode);
	WeaponStateComponent->AddEquipmentItemID(TurretDataAsset->EquipmentItemIDs);
	SetWeaponFireOffset();


}


void ANeonAITurretBase::OnRep_IsDead()
{
	if (bIsDead)
	{
		//销毁特效
		if (IsValid(TurretDataAsset->NeonTurretDestroyedFX))
		{
			UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
				this,
				TurretDataAsset->NeonTurretDestroyedFX,
				GetActorLocation() + TurretDataAsset->NeonTurretDestroyedFXOffset,
				FRotator(0, CurRotator.Yaw, 0),
				TurretDataAsset->NeonTurretDestroyedFXLifeTime);
		}
	}
	ChangeDestroyMesh(bIsDead);
}

bool ANeonAITurretBase::CurRotatorToTarget(FRotator TargetRotator, float DeltaTime)
{
	if (!TurretDataAsset)
	{
		return false;
	}

	if (TurretDataAsset->CalculateProjectileMode == ECalculateProjectileMode::FixedLaunchAngle)
	{
		if(WeaponType == EShootWeaponType::Projectile)
		{
			TargetRotator.Pitch =CurRotator.Pitch;
		}
		else
		{
			TargetRotator.Pitch = FMath::Clamp(TargetRotator.Pitch, TurretDataAsset->PitchMinAngle,
						   TurretDataAsset->PitchMaxAngle);
		}
	}else
	{
		TargetRotator.Pitch = FMath::Clamp(TargetRotator.Pitch, TurretDataAsset->PitchMinAngle,
								   TurretDataAsset->PitchMaxAngle);
	}
	switch (TurretDataAsset->TurretRotateMode)
	{
	case ETurretRotateMode::Lerp:
		CurRotator = FMath::Lerp(CurRotator, TargetRotator, FMath::Clamp(TurretDataAsset->RotateLerpRate * DeltaTime, 0.f, 1.f));
		break;
	case ETurretRotateMode::ConstantSpeed:
		// 匀速旋转，ConstantSpeedPerSecond 为每秒最大旋转角速度（度/秒）
		CurRotator = FMath::RInterpConstantTo(
			CurRotator,
			TargetRotator,
			DeltaTime,
			TurretDataAsset->ConstantSpeedPerSecond
		);
		break;
	default:
		break;
	}
	if (CurRotator.Vector().IsNearlyZero() || TargetRotator.Vector().IsNearlyZero())
	{
		return false;
	}
	//计算角度差，看是否在攻击角度内
	float DiffAngle = UNeonAIBlueprintLibrary::GetAngleDifferenceBetweenTwoVector(CurRotator.Vector(), TargetRotator.Vector(),false);
	DiffAngle = abs(DiffAngle);
	if (DiffAngle > TurretDataAsset->ShootAngleThresholdDeg)
	{
		return false;
	}
	else
	{
		return true;
	}
}

float ANeonAITurretBase::CalculateProjectileTargetAngle()
{
	if (!IsValid(WeaponStateComponent))
	{
		return 0;
	}
	FNeonAIShootTargetInfo ShootTargetInfo = WeaponStateComponent->GetShootTargetInfo();



	ULyraWeaponInstance* WeaponInstance = WeaponStateComponent->GetActiveEquipItemInstance();
	if (!WeaponInstance)
	{
		return 0;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0;
	}

	if (WeaponStateComponent->GetProjectileMode() == ECalculateProjectileMode::FixedLaunchAngle)
	{
		return 0;
	}
	if (!GetMesh())
	{
		return 0;
	}

	if (!TurretDataAsset)
	{
		return 0;
	}
	float DisToTarget = FVector::Distance(ShootTargetInfo.ShootTargetLocation,GetActorLocation());

	if (DisToTarget < TurretDataAsset->MinShootDistance)
	{
		return 0;
	}
	
	
	FVector RotateSocketLocation = GetActorLocation() + WeaponStateComponent->GetShootLocationOffset(CurRotator);
	const FProjectileData* ProjectileData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(
		ShootWeaponData->GrenadeRegistryID);
	if (!ProjectileData)
	{
		return 0;
	}

	
	float OutLaunchAngleDegrees = 0.f;
	UNeonBlueprintFunctionLibrary::CalculateProjectileAngle(RotateSocketLocation, ShootTargetInfo.ShootTargetLocation,
															ProjectileData->ThrowSpeed,
															WeaponStateComponent->GetProjectileMode() ==
															ECalculateProjectileMode::FixedInitialSpeedHighAngle,
															OutLaunchAngleDegrees,
															980.f * ProjectileData->GravityScale);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
	{
		if (UWorld* World = GetWorld())
		{
			DrawDebugSphere(World, ShootTargetInfo.ShootTargetLocation, 10.0, 5, FColor::Black, false, 5.0, 2.0f);
			DrawDebugSphere(World, RotateSocketLocation, 10.0, 5, FColor::Black, false, 5.0, 2.0f);
		}
	}
#endif
	return OutLaunchAngleDegrees;
}

bool ANeonAITurretBase::CheckNotCollisionToTarget()
{
	if (!WeaponStateComponent)
	{
		return false;
	}
	FVector RotateSocketLocation = GetActorLocation() + WeaponStateComponent->GetShootLocationOffset(CurRotator);
	FNeonAIShootTargetInfo ShootTargetInfo = WeaponStateComponent->GetShootTargetInfo();

	if (!ShootTargetInfo.IsValid())
	{
		return false;
	}
	FHitResult HitResult;
	TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	ActorsToIgnore.Add(ShootTargetInfo.ShootTarget);
	UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
		this, RotateSocketLocation, ShootTargetInfo.ShootTargetLocation,
		1.0f, false, HitResult, ActorsToIgnore);
	double CurrentTime = GetWorld()->GetTimeSeconds();

	if (HitResult.bBlockingHit)
	{
		if (CurrentTime - LastBlockedLogTime >= 1.0)
		{
			NEON_UE_LOG(this, LogNeonAIWeapon, Warning, TEXT("%s Shot blocked by Actor: %s"),
				*GetNameSafe(this),
				*GetNameSafe(HitResult.GetActor()));
            
			LastBlockedLogTime = CurrentTime;
		}
		return false;
	}
	return true;
}


void ANeonAITurretBase::ClampProjectilePitchAngleRange()
{
	// 当前只按Z轴高度变化和水平距离，忽略方向偏差。你可以根据需求添加方向限制。

	if (!IsValid(TurretDataAsset))
	{
		return;
	}
	if (!IsValid(WeaponStateComponent))
	{
		return;
	}
	FNeonAIShootTargetInfo ShootTargetInfo = WeaponStateComponent->GetShootTargetInfo();

	if (!GetMesh())
	{
		return;
	}
	FVector RotateSocketLocation = GetMesh()->GetSocketLocation(TurretDataAsset->PitchBoneName);

	ULyraWeaponInstance* WeaponInstance = WeaponStateComponent->GetActiveEquipItemInstance();
	if (!WeaponInstance)
	{
		return;
	}

	UNeonRocketDataAsset* ShootWeaponData = Cast<UNeonRocketDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponData)
	{
		return;
	}
	const FProjectileData* ProjectileData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(
		ShootWeaponData->GrenadeRegistryID);
	if (!ProjectileData)
	{
		return;
	}

	if (TurretDataAsset->MinShootDistance < 0.f || TurretDataAsset->MaxShootDistance < 0.f || TurretDataAsset->
		MinShootDistance > TurretDataAsset->MaxShootDistance)
	{
		NEON_UE_LOG(this, LogNeonAIActor, Warning, TEXT("射程参数无效"));
		return;
	}
	FVector StartLocation = RotateSocketLocation;

	// 计算目标点 在最大和最小攻击距离对应的位置 (假设目标在正前方)
	FVector TargetMin = StartLocation + FVector::UnitX() * TurretDataAsset->MinShootDistance;
	FVector TargetMax = StartLocation + FVector::UnitX() * TurretDataAsset->MaxShootDistance;

	float PitchMin = 0.f;
	float PitchMax = 0.f;
	if (ProjectileData->ThrowSpeed <= 0)
	{
		return;
	}
	UNeonBlueprintFunctionLibrary::CalculateProjectileAngle(
		StartLocation, TargetMin, ProjectileData->ThrowSpeed, WeaponStateComponent->GetProjectileMode() ==
		ECalculateProjectileMode::FixedInitialSpeedHighAngle, PitchMin, 980 * ProjectileData->GravityScale);
	UNeonBlueprintFunctionLibrary::CalculateProjectileAngle(
		StartLocation, TargetMax, ProjectileData->ThrowSpeed, WeaponStateComponent->GetProjectileMode() ==
		ECalculateProjectileMode::FixedInitialSpeedHighAngle, PitchMax, 980 * ProjectileData->GravityScale);

	if (WeaponStateComponent->GetProjectileMode() ==
		ECalculateProjectileMode::FixedInitialSpeedHighAngle)
	{
		Swap(PitchMin, PitchMax);
	}
	
	if (PitchMin == 0)
	{
		NEON_UE_LOG(this, LogNeonAIActor, Warning, TEXT("最小射程无有效发射角"));
		// 可根据需求默认给最小角度0
		PitchMin = -90.f;
	}
	if (PitchMax == 0)
	{
		NEON_UE_LOG(this, LogNeonAIActor, Warning, TEXT("最大射程无有效发射角"));
		PitchMax = 90.f;
	}


	TurretDataAsset->PitchMaxAngle = FMath::Min(PitchMax, 90.f);
	TurretDataAsset->PitchMinAngle = FMath::Max(PitchMin, -90.f);
}

FRotator ANeonAITurretBase::MakeTargetRotator_Implementation()
{
	if (!IsValid(WeaponStateComponent))
	{
		return FRotator::ZeroRotator;
	}
	FNeonAIShootTargetInfo ShootTargetInfo = WeaponStateComponent->GetShootTargetInfo();

	if (!GetMesh())
	{
		return FRotator::ZeroRotator;
	}
	if (!ShootTargetInfo.IsValid())
	{
		return FRotator::ZeroRotator;
	}
	FVector Dir = ShootTargetInfo.ShootTargetLocation - (GetActorLocation() + TurretDataAsset->NeonAimingStartOffset);
	Dir.Normalize();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

	if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
	{
		if (GetWorld())
		{
			
			DrawDebugSphere(GetWorld(), ShootTargetInfo.ShootTargetLocation, 10.0, 5, FColor::Black, false, 5.0, 2.0f);
			DrawDebugSphere(GetWorld(), GetActorLocation(), 10.0, 5, FColor::Black, false, 5.0, 2.0f);
			DrawDebugLine(GetWorld(), GetActorLocation(), ShootTargetInfo.ShootTargetLocation, FColor::Yellow, false, 10.0f, 0, 2.0f);

		}

	}
#endif
	
	FRotator TargetRotator = FRotator(asin(Dir.Z) * 180.f / UE_PI, atan2(Dir.Y, Dir.X) * 180.f / UE_PI, 0);
	FRotator ActorRotator = GetActorRotation();
	TargetRotator -= ActorRotator;
	float PitchAngle = CalculateProjectileTargetAngle();
	if (PitchAngle != 0)
	{
		TargetRotator.Pitch = PitchAngle;
	}
	return TargetRotator;
}
