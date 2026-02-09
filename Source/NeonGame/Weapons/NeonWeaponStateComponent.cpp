// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponStateComponent.h"

#include "AbilitySystemGlobals.h"
#include "AkGameplayStatics.h"
#include "LyraWeaponInstance.h"
#include "NeonBulletManager.h"
#include "NeonEquipmentShowActor.h"
#include "NeonGlobalWeaponDataAsset.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonPickCardShootWeaponInstance.h"
#include "NeonReticleWidgetBase.h"
#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponDefine.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Character/LyraPawnData.h"
#include "Input/LyraInputComponent.h"
#include "Input/LyraInputConfig.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Engine/Canvas.h"
#include "Equipment/NeonExplosionSystemStatics.h"
#include "Equipment/Projectile/Data/ProjectileDefinition.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment_Damage.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

UNeonWeaponStateComponent::UNeonWeaponStateComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;
}

// Called when the game starts
void UNeonWeaponStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>())
	{
		LyraCharacter->SetWeaponStateComponent(this);
		if (!LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.IsAlreadyBound(this, &ThisClass::OnCharacterStateChangeEvent))
		{
			LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.AddDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
	}
	}

	//bind Events
	if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
	{
		if (!DamageManagerSubsystem->OnDamageKilled.IsAlreadyBound(this, &ThisClass::OnDamageKilled))
		{
			DamageManagerSubsystem->OnDamageKilled.AddDynamic(this, &ThisClass::OnDamageKilled);
		}
	}
}

void UNeonWeaponStateComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	//unbind Events
	if (ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>())
	{
		if (LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.IsAlreadyBound(this, &ThisClass::OnCharacterStateChangeEvent))
		{
			LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.RemoveDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
		}
	}
	
	if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
	{
		if (DamageManagerSubsystem->OnDamageKilled.IsAlreadyBound(this, &ThisClass::OnDamageKilled))
		{
			DamageManagerSubsystem->OnDamageKilled.RemoveDynamic(this, &ThisClass::OnDamageKilled);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UNeonWeaponStateComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}


void UNeonWeaponStateComponent::OnInputFire(FGameplayTag InputTag)
{
	if (InputTag == FireInputTag)
	{
		if (!bIsPressFireBtn)
		{
			bIsPressFireBtn = true;
			bIsPressFireBtnForFireStateCheck = true;
			PressID++;
			CheckCurrentWeaponIsEmptyBulletAndPlayEffect();
			OnWeaponInputChange.Broadcast(bIsPressFireBtn);
		}
	}
}

void UNeonWeaponStateComponent::OnReleaseFire(FGameplayTag InputTag)
{
	if (InputTag == FireInputTag)
	{
		bIsPressFireBtn = false;
		OnWeaponInputChange.Broadcast(bIsPressFireBtn);
		if (bShouldReleaseFire)
		{
			bIsPressFireBtnForFireStateCheck = false;
			SetIsFiring(false);
		}
	}
}

void UNeonWeaponStateComponent::TickTryBindFireAction(float DelaTime)
{
	if (bIsBindingFireAction) return;
	TryBindFireAction();
}

void UNeonWeaponStateComponent::TryBindFireAction_Implementation()
{
	if (bIsBindingFireAction) return;

	if (ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>())
	{
		if (APawn* Pawn = GetPawn<APawn>())
		{
			ULyraInputComponent* LyraIC = Cast<ULyraInputComponent>(Pawn->InputComponent);
			if (LyraIC)
			{
				if (const ULyraPawnExtensionComponent* PawnExtComp =
					ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn))
				{
					if (const ULyraPawnData* PawnData = PawnExtComp->GetPawnData<ULyraPawnData>())
					{
						if (const ULyraInputConfig* InputConfig = PawnData->InputConfig)
						{
							LyraIC->BindSingleNativeAction(InputConfig, FireInputTag, this, &ThisClass::OnInputFire,
							                               &ThisClass::OnReleaseFire, /*out*/ AblilityBindHandles);
							bIsBindingFireAction = true;
							NEON_UE_CLOG(Pawn, LogNeonWeapon,Important,TEXT("BindFireAction Success"));
						}
					}
				}
			}
		}
	}
}

void UNeonWeaponStateComponent::OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue)
{
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(GetPawn<ALyraCharacter>()))
	{
		if (State == ENeonCharacterState::GunADS || State == ENeonCharacterState::GunReload)
		{
			RefreshCrosshairVisible();
		}
	}
}

void UNeonWeaponStateComponent::SetLookAtLocation(const FVector& NewLookAtLocation)
{
	LookAtLocation = NewLookAtLocation;
}

FVector UNeonWeaponStateComponent::GetLookAtLocation()
{
	return LookAtLocation;
}

bool UNeonWeaponStateComponent::AimTraceDetect_Implementation(float DeltaTime)
{
	ALyraCharacter* Character = GetPawn<ALyraCharacter>();
	if (!Character) return false;
	if (Character->IsBotControlled()) return false;
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
	{
		return false;
	}
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return false;

	const UNeonGlobalWeaponDataAsset* GlobalWeaponData = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponData) return false;

	AimDetectTimer += DeltaTime;
	if (AimDetectTimer < GlobalWeaponData->AimDetectInterval)
	{
		return LastFrameIsAimTargetValid;
	}
	AimDetectTimer = 0.f;

	FVector CameraPos = FVector::ZeroVector;
	FVector CameraDir = FVector::ZeroVector;
	ShootWeaponInstance->GetCameraPositionAndDirection(Character, CameraPos, CameraDir);
	FVector EndPos = CameraPos + CameraDir * GlobalWeaponData->AimDetectRange;

	FHitResult HitResult;
	TArray<TWeakObjectPtr<const AActor>> MoveIgnoreActors;
	MoveIgnoreActors.Add(Character);

	if (UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(Character, CameraPos, EndPos,
	                                                              0, false, HitResult, MoveIgnoreActors))
	{
		ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(HitResult.GetActor());
		if (!CharacterBase) return false;

		if (!CharacterBase->IsAlive()) return false;

		if (CharacterBase != CurrentAimTarget.Get())
		{
			CurrentAimTarget = CharacterBase;
		}

		return true;
	}
	return false;
}

void UNeonWeaponStateComponent::UpdateWidgetPrdictLocation_Implementation(float DeltaTime)
{
	if (!IsValid(CurrentReticleWidget)) return;
	ALyraCharacter* Character = GetPawn<ALyraCharacter>();
	if (!Character) return;
	if (Character->IsBotControlled()) return;
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
	{
		return;
	}
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (!ShootWeaponDataAsset->CrossHairAdjustBulletStartShootDirHitLocation) return;

	const UNeonGlobalWeaponDataAsset* GlobalWeaponData = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponData) return;

	WidgetPrdictLocationDetectTimer += DeltaTime;
	if (WidgetPrdictLocationDetectTimer < GlobalWeaponData->WidgetPrdictLocationDetectInterval)
	{
		return;
	}
	WidgetPrdictLocationDetectTimer = 0.f;

	if (!GetIsFiring() || !ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocation)
	{
		FVector FirePos = FVector(0, 0, 0);
		FVector FireDir = FVector(0, 0, 0);
		float HitDistance = -1;
		ShootWeaponInstance->GetShootBeginPosAndDir(Character, FirePos, FireDir, HitDistance);
		FVector TargetLocation = FVector::ZeroVector;
		if (HitDistance > 0)
		{
			TargetLocation = FirePos + HitDistance * FireDir;
		}
		if (HitDistance < 0)
		{
			float ToPrdictWidgetLength = FVector::Distance(FirePos,LookAtLocation);
			FHitResult HitResult;
			TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore = ShootWeaponInstance->
				GetShootWeaponIgnoreActors(Character);
			UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(
				this, FirePos, FirePos + ToPrdictWidgetLength * FireDir,
				1.0f, false, HitResult, ActorsToIgnore);
			if (HitResult.bBlockingHit)
			{
				TargetLocation = HitResult.Location;
			}
			else
			{
				TargetLocation = FirePos + ToPrdictWidgetLength * FireDir;
			}
			FVector FireStart = FirePos;
			FVector FireEnd = FirePos + (ToPrdictWidgetLength * FireDir);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (CvarShootWeaponDrawBulletPredictHit.GetValueOnGameThread() > 0)
			{
				// 根据结果确定终点和颜色
				FVector TraceDrawEnd = HitResult.bBlockingHit ? HitResult.ImpactPoint : FireEnd;
				FColor TraceColor = HitResult.bBlockingHit ? FColor::Green : FColor::Red;

				// 绘制线条
				DrawDebugLine(GetWorld(), FireStart, TraceDrawEnd, TraceColor, false, 0.f, 0, 1.5f);

				// 如果击中了，再画一个红色的小球表示击中点
				if (HitResult.bBlockingHit)
				{
					DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 5.0f, 12, FColor::Yellow, false, 0.0f);
				}
			}
#endif
		}

		CurrentReticleWidget->UpdateTargetCirclePredictLocation(ShootWeaponInstance, TargetLocation);
	}
}

// Called every frame
void UNeonWeaponStateComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	ALyraCharacter* Character = GetPawn<ALyraCharacter>();

	PrintLyraCharacterASCGameplayTagsTimer += DeltaTime;

	//Autonomous
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
	{
		TickTryBindFireAction(DeltaTime);

		UpdatePendingUploadSimulateBullets(DeltaTime);
		
		UpdateTaserReitcleWidget(DeltaTime);

		//update predict location
		UpdateWidgetPrdictLocation(DeltaTime);
	}


	//simulate
	TickDetectSimulateAndDSFireState(DeltaTime);
}

bool UNeonWeaponStateComponent::PrintLyraCharacterASCGameplayTags(const ULyraGameplayAbility* GA,
	FString& Result,const FGameplayTagContainer* ActivationRequired, const FGameplayTagContainer* ActivationBlocked)
{
	Result = TEXT("From WeaponStateComponent PrintInfo:");
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return false;

	UNeonGlobalWeaponDataAsset* GlobalWeaponData = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponData) return false;
	
	if (PrintLyraCharacterASCGameplayTagsTimer >= GlobalWeaponData->PrintForbiddenFireLogInterval)
	{
		PrintLyraCharacterASCGameplayTagsTimer = 0.f;
		Result += UNeonBlueprintFunctionLibrary::PrintLyraCharacterASCGameplayTags(OwnerCharacter, GA, ActivationRequired, ActivationBlocked);
		return true;
	}
	
	return false;
}

void UNeonWeaponStateComponent::SetShouldForbiddentReleaseFireByContinueFire_Implementation(bool bShould)
{
	bShouldReleaseFire = bShould;
	if (!bShouldReleaseFire)
	{
		bIsPressFireBtnForFireStateCheck = true;
	}
	else
	{
		if (!bIsPressFireBtn)
		{
			bIsPressFireBtnForFireStateCheck = false;
			SetIsFiring(false);
		}
	}
}

void UNeonWeaponStateComponent::WeaponShootBroadCast(UNeonShootWeaponInstance* WeaponInstance)
{
	OnWeaponShoot.Broadcast(WeaponInstance);
	if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(this))
	{
		GlobalWeaponSubsystem->OnAnyOneOnShoot.Broadcast(GetPawn<ALyraCharacter>(), WeaponInstance);
	}
}

void UNeonWeaponStateComponent::CheckShouldSetFireFalseWhenFireGAEnd_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	ALyraCharacter* OwnerCharacter = GetOwner<ALyraCharacter>();
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
	{
		return;
	}
	
	if (!WeaponInstance)
	{
		SetIsFiring(false);
	}

	if (WeaponInstance != ActiveEquipItemInstance.Get())
	{
		SetIsFiring(false);
	}

	if (WeaponInstance -> GetLeftBulletNum() <= 0 || !bIsPressFireBtnForFireStateCheck)
	{
		SetIsFiring(false);
	}
}

void UNeonWeaponStateComponent::OnWeaponHitNotify(UNeonShootWeaponInstance* WeaponInstance,
                                                  AActor* HitCharacter)
{
	OnWeaponHitTarget.Broadcast(WeaponInstance, HitCharacter);
}

void UNeonWeaponStateComponent::OnDamageKilled(AActor* Target, const FNeonDamageContext& DamageContext,
                                               const FNeonDamageResult& DamageResult)
{
	ANeonCharacterBase* TargetCharacter = Cast<ANeonCharacterBase>(Target);
	if (!TargetCharacter) return;
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	//自杀不累计
	if (TargetCharacter == OwnerCharacter)
	{
		return;
	}

	if (DamageContext.Instigator == OwnerCharacter)
	{
		OnWeaponKillTarget.Broadcast(Cast<UNeonShootWeaponInstance>(DamageContext.DamageCausersAddtional),
		                             TargetCharacter);
		NotifyClientOnDamageKilled(Target, DamageContext);
	}
}

void UNeonWeaponStateComponent::NotifySimulateOnReloadEnd_Implementation(UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_SimulatedProxy)
	{
		OnReloadEndAction(ShootWeaponInstance);
	}
}

void UNeonWeaponStateComponent::OnReloadEndAction_Implementation(UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		NotifySimulateOnReloadEnd(ShootWeaponInstance);
	}
	OnWeaponReloadEnd.Broadcast(ShootWeaponInstance);
	if (ShootWeaponInstance)
	{
		ShootWeaponInstance->OnReloadEnd();
	}
}

void UNeonWeaponStateComponent::NotifySimulateOnReloadStart_Implementation(
	UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_SimulatedProxy)
	{
		OnReloadStartAction(ShootWeaponInstance);
	}
}

void UNeonWeaponStateComponent::OnReloadStartAction_Implementation(UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		NotifySimulateOnReloadStart(ShootWeaponInstance);
	}

	if (ShootWeaponInstance)
	{
		OnWeaponReloadStart.Broadcast(ShootWeaponInstance);
		ShootWeaponInstance->OnReloadStart();
	}
}

void UNeonWeaponStateComponent::NotifySimulatePumpReload_Implementation(int32 ServerNotifyLeftBulletNum,
                                                                        int32 ServerNotifySpareBulletNum,
                                                                        int32 ServerNotifyAddBulletNum)
{
	if (GetOwnerRole() != ROLE_SimulatedProxy) return;

	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (ShootWeaponInstance)
	{
		ShootWeaponInstance->StartPumpReload(ServerNotifyAddBulletNum, ServerNotifyLeftBulletNum,
		                                     ServerNotifySpareBulletNum);
	}
}

void UNeonWeaponStateComponent::OnReloadDoneAction_Implementation(int32 ServerNotifyLeftBulletNum,
                                                                  int32 ServerNotifySpareBulletNum,
                                                                  UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (ShootWeaponInstance)
	{
		ShootWeaponInstance->SetLeftBulletNum(ServerNotifyLeftBulletNum);
		ShootWeaponInstance->OnReloadDone(ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum);
		OnWeaponReloadDone.Broadcast(ShootWeaponInstance, ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum);
	}
}

void UNeonWeaponStateComponent::NotifySimulateOnReloadDone_Implementation(
	int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum, UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_SimulatedProxy)
	{
		OnReloadDoneAction(ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum, ShootWeaponInstance);
	}
}

void UNeonWeaponStateComponent::NotifyClientOnDamageKilled_Implementation(AActor* Target,
                                                                          const FNeonDamageContext& DamageContext)
{
	ANeonCharacterBase* TargetCharacter = Cast<ANeonCharacterBase>(Target);
	if (!TargetCharacter) return;
	if (TargetCharacter->GetLocalRole() == ROLE_Authority) return;
	OnWeaponKillTarget.Broadcast(Cast<UNeonShootWeaponInstance>(DamageContext.DamageCausersAddtional), TargetCharacter);
}

ULyraWeaponInstance* UNeonWeaponStateComponent::GetActiveEquipItemInstance()
{
	//尝试再去EquipmentManagerComponent查找 可能赋值的时候NeonWeaponStateComponent还未同步
	if (!ActiveEquipItemInstance.IsValid())
	{
		ANeonCharacterBase* Character = GetPawn<ANeonCharacterBase>();
		if (Character)
		{
			ULyraEquipmentManagerComponent* EquipmentManagerComponent = Character->FindComponentByClass<
				ULyraEquipmentManagerComponent>();
			if (EquipmentManagerComponent)
			{
				ULyraWeaponInstance* LyraWeaponInstance = Cast<ULyraWeaponInstance>(
					EquipmentManagerComponent->GetFirstInstanceOfType(ULyraWeaponInstance::StaticClass()));
				if (LyraWeaponInstance)
				{
					SetActiveEquipItemInstance(LyraWeaponInstance);
				}
			}
		}
	}
	return ActiveEquipItemInstance.Get();
}

USkeletalMeshComponent* UNeonWeaponStateComponent::GetActiveShowSkeletalMesh()
{
	ULyraWeaponInstance* LyraWeaponInstance = GetActiveEquipItemInstance();
	if (nullptr == LyraWeaponInstance)
	{
		return nullptr;
	}
	ANeonEquipmentShowActor* NeonEquipmentShowActor = Cast<ANeonEquipmentShowActor>(LyraWeaponInstance->GetShowActor());
	if (nullptr == NeonEquipmentShowActor)
	{
		return nullptr;
	}
	return NeonEquipmentShowActor->GetShowSkeletalMesh();
}

int32 UNeonWeaponStateComponent::GetFirePressID_Implementation()
{
	return PressID;
}

bool UNeonWeaponStateComponent::GetCurrentShootWeaponBullet3DUILocation_Implementation(FVector& Location)
{
	Location = FVector::ZeroVector;
	if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance()))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(
			ShootWeaponInstance->GetWeaponData()))
		{
			if (ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(
				ShootWeaponInstance->GetShowActor()))
			{
				if (USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh())
				{
					Location = WeaponMesh->GetSocketTransform(ShootWeaponData->Bullet3DUIFireSocket).GetLocation();
					return !ShootWeaponData->bCollapse3DUI;
				}
			}
		}
	}
	return false;
}

void UNeonWeaponStateComponent::OnWeaponFireAction_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	OnWeaponStartFire.Broadcast(WeaponInstance);
	if (WeaponInstance)
	{
		WeaponInstance->OnStartFire();
	}
}

void UNeonWeaponStateComponent::OnWeaponShootAction_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	UWorld* World = GetWorld();
	if (!World) return;
	
	ANeonCharacterBase* OwnerCharacter = GetPawn<ANeonCharacterBase>();
	if (!OwnerCharacter) return;

	if (!WeaponInstance) return;

	WeaponShootBroadCast(WeaponInstance);
	SetIsFiring(true);

	WeaponInstance->OnShoot();

	ContinueShootCount++;
	
	//主端玩家才需要处理 模拟端和DS走其它方式
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
	{
		//点射可能会在shoot前就监听的按键抬起 这样的话松了按键还会处于fire状态 所以这里再加个判断
		if (!bIsPressFireBtnForFireStateCheck)
		{
			SetIsFiring(false);
		}

		if (WeaponInstance->GetLeftBulletNum() <= 0 && !WeaponInstance -> GetFireGAIsActive())
		{
			SetIsFiring(false);
		}
	}

	SimulateAndDSDetectFireStateTimer = 0.f;
}

void UNeonWeaponStateComponent::OnWeaponStopFireAction_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	OnWeaponStopFire.Broadcast(WeaponInstance);
	if (WeaponInstance)
	{
		WeaponInstance->OnStopFire();
	}
	ContinueShootCount = 0;
}

void UNeonWeaponStateComponent::OnWeaponJumpBulletAction_Implementation(UNeonShootWeaponInstance* WeaponInstance, FHitResult& HitResult)
{
	OnWeaponJumpBullet.Broadcast(WeaponInstance);

	if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(this))
	{
		GlobalWeaponSubsystem->OnCharacterBulletJump.Broadcast(GetPawn<ALyraCharacter>(), WeaponInstance, HitResult);
	}
}

void UNeonWeaponStateComponent::OnProjectileJumpAction(bool bBlock) const
{
	if (bBlock)
	{
		OnWeaponBlockBullet.Broadcast(nullptr);
	}
	else
	{
		OnWeaponJumpBullet.Broadcast(nullptr);
	}
}

void UNeonWeaponStateComponent::OnWeaponBlockBulletAction_Implementation(
	UNeonShootWeaponInstance* WeaponInstance)
{
	OnWeaponBlockBullet.Broadcast(WeaponInstance);
}

void UNeonWeaponStateComponent::ServerHandleActualBulletUploadInfo_Implementation(
	const TArray<FShootWeaponBulletUploadInfo>& Info)
{
	if (Info.Num() <= 0)
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo Info.Num() <= 0"));
		return;
	}

	UNeonBulletManager* BulletManager = UNeonBulletManager::Get(this);
	if (!IsValid(BulletManager))
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo BulletManager IsValid false"));
		return;
	}

	ALyraCharacter* OwnerCharacter = GetOwner<ALyraCharacter>();
	if (!IsValid(OwnerCharacter))
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo OwnerCharacter IsValid false"));
		return;
	}


	CacheBroadcastInfoList.Reset();
	for (auto& BulletUploadInfo : Info)
	{
		//先获取当前子弹穿透层数的记录
		int32 CurrentPenetrateActorCount = BulletManager->GetCurrentBulletPenetrateActualActorNum(OwnerCharacter,
			BulletUploadInfo.OwnWeaponInstance.Get(), BulletUploadInfo.ShootID);

		//服务器射出的子弹数校验消耗
		if (BulletUploadInfo.HitType != EBulletUploadHitType::Jump && BulletUploadInfo.HitType !=
			EBulletUploadHitType::Penetrate)
		{
			bool CheckPass = true;
			if (BulletUploadInfo.bIsSplitBullet)
			{
				if (!BulletManager->UseServerCacheSplitBulletNum(OwnerCharacter,
				                                                 BulletUploadInfo.OwnWeaponInstance.Get(), 1))
				{
					CheckPass = false;
					NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Error,
					       TEXT("ServerHandleActualBulletUploadInfo UseServerCacheSplitBulletNum false"));
				}
			}
			else
			{
				if (!BulletManager->
					UseServerCacheBulletNum(OwnerCharacter, BulletUploadInfo.OwnWeaponInstance.Get(), 1))
				{
					CheckPass = false;
					NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Error,
					       TEXT("ServerHandleActualBulletUploadInfo UseServerCacheBulletNum false"));
				}
			}

			if (!CheckPass)
			{
				continue;
			}
		}

		//穿透次数检验消耗
		if (BulletUploadInfo.HitType == EBulletUploadHitType::Penetrate)
		{
			if (BulletUploadInfo.OwnWeaponInstance.Get())
			{
				if (!BulletManager->UseBulletPenetrateNum(OwnerCharacter,
				                                          BulletUploadInfo.OwnWeaponInstance.Get(),
				                                          BulletUploadInfo.HitInfoData.Actor.Get(),
				                                          BulletUploadInfo.ShootID))
				{
					NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Error,
					       TEXT("ServerHandleActualBulletUploadInfo UseBulletPenetrateNum false"));
					continue;
				}
			}
			else
			{
				NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Error,
				       TEXT("ServerHandleActualBulletUploadInfo Penetrate failed because OwnWeaponInstance is null"));
				continue;
			}
		}

		if (!IsValid(BulletUploadInfo.HitInfoData.Actor.Get()))
		{
			//没击中的情况先continue
			//后续看情况是否要广播之类的
			continue;
		}

		//服务器击中反作弊校验
		if (BulletUploadInfo.HitType != EBulletUploadHitType::Jump && !CheckServerShootValid(
			OwnerCharacter, BulletUploadInfo.HitInfoData.Actor.Get(),
			BulletUploadInfo.OwnWeaponInstance.Get(),
			BulletUploadInfo.StartPos, BulletUploadInfo.FinalPos))
		{
			//暂时关闭，目前只留子弹数校验
			//TODO:如果不是分裂弹而是母弹 反作弊没通过的话 要把分裂弹的缓存数目扣除
			// NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo CheckServerShootValid false"));
			//continue;
		}

		if (CvarShootWeaponBulletLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Log,
			       TEXT(
				       "ServerHandleBulletUploadInfoList  HitActor{%s}  HitComp{%s}  BoneName{%s}  Location{%s}  Item{%d}"
			       ),
			       *(BulletUploadInfo.HitInfoData.Actor.IsValid() ? BulletUploadInfo.HitInfoData.Actor->GetName() : TEXT
				       ("Null")),
			       *(BulletUploadInfo.HitInfoData.Component.IsValid() ? BulletUploadInfo.HitInfoData.Component->GetName(
			       ) : TEXT("Null")),
			       *BulletUploadInfo.HitInfoData.BoneName.ToString(),
			       *BulletUploadInfo.HitInfoData.Location.ToString(),
			       BulletUploadInfo.HitInfoData.HitItem);
		}

		CacheBroadcastInfoList.Add(BulletUploadInfo);

		//击中怪物上报
		if (BulletUploadInfo.OwnWeaponInstance.Get() && Cast<ANeonCharacterBase>(
			BulletUploadInfo.HitInfoData.Actor.Get()))
		{
			BulletUploadInfo.OwnWeaponInstance->ReportHitShoot(1);
		}

		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(BulletUploadInfo.HitInfoData.Actor.Get()))
		{
			if (BulletUploadInfo.OwnWeaponInstance.Get())
			{
				if (!AICharacter->IsAlive())
				{
					BulletUploadInfo.OwnWeaponInstance->AddHitDeathMonsters(1);
				}
					AICharacter->ShootWeaponHit(OwnerCharacter, BulletUploadInfo.HitType == EBulletUploadHitType::Jump);
				// 通知怪物被击中
			}
		}

		if (BulletUploadInfo.HitType == EBulletUploadHitType::Jump)
		{
			FHitResult HitResult = BulletUploadInfo.GenerateHitResultFromHitInfoData(
				BulletUploadInfo.HitInfoData, BulletUploadInfo.StartPos);
			OnWeaponJumpBulletAction(BulletUploadInfo.OwnWeaponInstance.Get(), HitResult);
		}

		//ApplyDamage
		if ((BulletUploadInfo.HitType == EBulletUploadHitType::Normal || BulletUploadInfo.HitType ==
				EBulletUploadHitType::Penetrate)
			&& BulletUploadInfo.OwnWeaponInstance.Get())
		{
			float StockpileValue = 0.f;
			if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
				BulletUploadInfo.OwnWeaponInstance.Get()->GetWeaponData()))
			{
				//如果是蓄力武器，先检查蓄力值
				if (UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<
					UNeonShootStockpileWeaponInstance>(BulletUploadInfo.OwnWeaponInstance.Get()))
				{
					StockpileValue = StockpileWeaponInstance->GetFireStockpileValue(BulletUploadInfo.ShootID);
					if (BulletUploadInfo.HitType != EBulletUploadHitType::Penetrate)
					{
						StockpileWeaponInstance->RemoveFireStockpileValue(BulletUploadInfo.ShootID);
					}

					if (StockpileValue < ShootWeaponDataAsset->StockpileThroldValue)
					{
						NEON_UE_LOG(OwnerCharacter,LogNeonWeapon, Error,
						       TEXT("ServerHandleActualBulletUploadInfo FireStockpileValueCheck failed "
							       "because Value is [%f]"),
						       StockpileWeaponInstance -> GetFireStockpileValue(BulletUploadInfo.ShootID));
						return;
					}
				}

				ServerApplyDamageFromHitResult(BulletUploadInfo.OwnWeaponInstance.Get(), BulletUploadInfo,
				                               BulletUploadInfo.GenerateHitResultFromHitInfoData(
					                               BulletUploadInfo.HitInfoData, BulletUploadInfo.StartPos),
				                               BulletManager->GetCurrentBulletPenetrateActualActorNum(
					                               OwnerCharacter, BulletUploadInfo.OwnWeaponInstance.Get(),
					                               BulletUploadInfo.ShootID),
				                               1.0f, StockpileValue);

				//范围伤害
				//TODO:有效性 AntiCheck
				if (BulletUploadInfo.OwnWeaponInstance->GetIsCanDamageMulti() && !BulletUploadInfo.bIsSplitBullet)
				{
					for (const FWeaponHitInfoData& MultiHitInfo : BulletUploadInfo.MultiHitInfoData)
					{
						AActor* MultiHitActor = MultiHitInfo.Actor.Get();
						if (!MultiHitActor)
						{
							continue;
						}

						//策划后面改主意了直击和范围伤害都要吃
						// if (MultiHitActor == BulletUploadInfo.HitInfoData.Actor.Get())
						// {
						// 	continue;
						// }

						FHitResult MultiHitResult = BulletUploadInfo.GenerateHitResultFromHitInfoData(
							MultiHitInfo, BulletUploadInfo.FinalPos);

						FShootWeaponBulletUploadInfo RangeBulletInfo = BulletUploadInfo;
						RangeBulletInfo.HitInfoData = MultiHitInfo;
						
						ServerApplyDamageFromHitResult(BulletUploadInfo.OwnWeaponInstance.Get(), RangeBulletInfo,
						                               MultiHitResult, 0, 1.0f, StockpileValue, true);
					}
				}
			}
		}
	}

	if (CacheBroadcastInfoList.Num() > 0)
	{
		MulticastHandleActualBulletUploadInfo(CacheBroadcastInfoList);
	}
}

void UNeonWeaponStateComponent::ServerApplyDamageFromHitResult(UNeonShootWeaponInstance* WeaponInstance,
                                                               const FShootWeaponBulletUploadInfo& BulletInfo,
                                                               const FHitResult& HitResult, int32 CurrentPenetrateCount,
                                                               float DamageMultiplier, float StockpileValue,
                                                               bool bIsDamgeMulti)
{
	if (!WeaponInstance)
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Warning, TEXT("ApplyDamageForHit failed: WeaponInstance is nullptr"));
		return;
	}

	UWorld* World = WeaponInstance->GetWorld();
	if (!World)
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Warning, TEXT("ApplyDamageForHit failed: World is nullptr"));
		return;
	}

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset)
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Warning, TEXT("ApplyDamageForHit failed: ShootWeaponDataAsset is nullptr"));
		return;
	}

	float AttackLevel = WeaponInstance->GetCommonDamageConfig().AttackLevel;

	float WeaponDamage = WeaponInstance->GetDamage() * DamageMultiplier;

	// 蓄力相关处理
	if (UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(
		WeaponInstance))
	{
		// 蓄力伤害曲线比例
		float StockpileExtraRate = FMath::GetRangePct(
			ShootWeaponDataAsset->StockpileThroldValue,
			ShootWeaponDataAsset->StockpileBoomValue,
			StockpileValue);

		if (ShootWeaponDataAsset->StockplieDamageCurve)
		{
			WeaponDamage = ShootWeaponDataAsset->StockplieDamageCurve->GetFloatValue(StockpileExtraRate);
		}

		// 攻击等级根据蓄力值调整
		AttackLevel = StockpileWeaponInstance->GetAttackLevel(StockpileValue);
	}

	//伤害衰减曲线 TODO:AntiCheck
	if (ShootWeaponDataAsset->DamageFalloffCurve) 
	{
		float Distance = (BulletInfo.StartPos - BulletInfo.FinalPos).Size();
		float DamageFalloff = ShootWeaponDataAsset->DamageFalloffCurve->GetFloatValue(Distance);
		WeaponDamage *= DamageFalloff;
	}

	// 穿透伤害削减
	WeaponDamage *= (1 - ShootWeaponDataAsset->BulletPerPenetrateDamageDiscount * CurrentPenetrateCount);
	WeaponDamage = FMath::Max(WeaponDamage, 0.0f);

	// 子弹等级加成
	float BulletLevelDamageMultiplier = 1.f;
	int32 AttackLevelAdd = 0;
	UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(World, WeaponInstance->GetCurrentMagazineItemID(), BulletLevelDamageMultiplier, AttackLevelAdd);
			WeaponDamage *= BulletLevelDamageMultiplier;
			AttackLevel += AttackLevelAdd;

	// 分裂弹伤害系数
	if (BulletInfo.bIsSplitBullet && ShootWeaponDataAsset->bIsSplit)
	{
		WeaponDamage *= ShootWeaponDataAsset->SplitDamageMultipler;
	}

	FNeonDamageContext DamageContext;
	DamageContext.DamageCausersAddtional = WeaponInstance;
	DamageContext.DamageHitResult = HitResult;
	DamageContext.Instigator = GetDamageInstigator();
	DamageContext.DamageCauser = WeaponInstance -> GetPawn();
	DamageContext.DamageCauserExtendInfo.AdditionalDamageTag = GetAdditionalDamageTag(
		DamageContext.Instigator.Get(), HitResult.GetActor());

	DamageContext.Damage = WeaponDamage;
	DamageContext.DamageTypeTag = ShootWeaponDataAsset->DamageTypeTag;
	DamageContext.CommonDamageInfo = WeaponInstance->GetCommonDamageConfig();
	DamageContext.CommonDamageInfo.AttackLevel = AttackLevel;

	if (bIsDamgeMulti)
	{
		if (TSubclassOf<UProjectileDefinition> ProjectileDefinition = WeaponInstance -> GetProjectileDefinitionClass())
		{
			if(const UProjectileDefinition* Definition = GetDefault<UProjectileDefinition>(ProjectileDefinition))
			{
				if (const UProjectileFragment_Damage* DamageFragment =Cast<UProjectileFragment_Damage>(Definition -> FindFragmentByClass(UProjectileFragment_Damage::StaticClass())))
				{
					UNeonExplosionSystemStatics::ApplyExplosionDamage(DamageContext.Instigator.Get(),DamageContext.DamageCauser.Get(),HitResult.GetActor(),
                    			HitResult,DamageFragment ->ExplosionParams,BulletLevelDamageMultiplier);
				}
			}
		}
	}
	else
	{
		FNeonDamageResult DamageResult = UNeonHitCommon::ApplyDamage(HitResult.GetActor(), DamageContext);
		if (CvarShootWepaonDrawPanelDebug.GetValueOnGameThread() > 0)
		{
			ClientSetDebugLastBulletRealDamage(DamageResult.ActualDamage);
		}
	}
	
	// 处理Buff
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(World))
	{
		if (ShootWeaponDataAsset->bIsApplyBurnBuff)
		{
			FBuffContext BuffContext;
			BuffContext.HitResult = HitResult;
			BuffManager->AddBuff(HitResult.GetActor(), ShootWeaponDataAsset->BurnBuffConfig, BuffContext,
			                     DamageContext.Instigator.Get());
		}
	}
}

void UNeonWeaponStateComponent::SendSimulateBulletHitResultToClient_Implementation(const TArray<FShootWeaponBulletUploadInfo>& SimulationHitArray)
{
	UNeonBulletManager* BulletManager = UNeonBulletManager::Get(this);
	if (!IsValid(BulletManager))
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Error, TEXT("SendSimulateBulletHitResultToClient BulletManager IsValid false"));
		return;
	}

	TArray<FShootWeaponBulletUploadInfo> FixedSimulationHitArray;
	if (UNeonShootWeaponInstance* WeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance()))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
			WeaponInstance->GetWeaponData()))
		{
			for (FShootWeaponBulletUploadInfo SimulateHit : SimulationHitArray)
			{

				
				if (GetActiveShowSkeletalMesh() && ShootWeaponDataAsset->FireSocketName != NAME_None)
				{
					SimulateHit.StartPos = GetActiveShowSkeletalMesh()->GetSocketLocation(
						ShootWeaponDataAsset->FireSocketName);
					SimulateHit.JumpPos = SimulateHit.StartPos;
				}
				if (SimulateHit.HitInfoData.Actor.Get())
				{
					if (USkeletalMeshComponent* SMC = SimulateHit.HitInfoData.Actor.Get()->GetComponentByClass<
						USkeletalMeshComponent>())
					{
						FVector HitLocation = SMC->GetBoneLocation(SimulateHit.HitInfoData.BoneName);
						SimulateHit.HitInfoData.Location = HitLocation;
						SimulateHit.Vel = SimulateHit.Vel.Length() * (HitLocation - SimulateHit.StartPos).
							GetSafeNormal();
					}
				}
				FixedSimulationHitArray.Add(SimulateHit);
			}
		}
	}
	ANeonCharacterBase* Character =  Cast<ANeonCharacterBase>(GetOwner());
	if (Character != nullptr)
	{
		if (FixedSimulationHitArray.Num() > 0)
		{
			BulletManager->FillSimulateHit(Character,FixedSimulationHitArray);
		}else
		{
			BulletManager->FillSimulateHit(Character,SimulationHitArray);

		}
	}
}

FGameplayTagContainer UNeonWeaponStateComponent::GetAdditionalDamageTag(AActor* Instigator, AActor* Target)
{
	FGameplayTagContainer AdditionalDamageTagContainer;
	AdditionalDamageTagContainer.AppendTags(GetGhostTriggerAdditionalDamageTag(Instigator, Target));
	return AdditionalDamageTagContainer;
}

FGameplayTagContainer UNeonWeaponStateComponent::GetGhostTriggerAdditionalDamageTag(AActor* Instigator, AActor* Target)
{
	if (!Instigator || !Target) return FGameplayTagContainer();

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Instigator);
	if (!LyraCharacter) return FGameplayTagContainer();

	ULyraAbilitySystemComponent* LyraASC = LyraCharacter->GetLyraAbilitySystemComponent();
	if (!LyraASC) return FGameplayTagContainer();

	const bool bIsPlayer = UNeonBlueprintFunctionLibrary::IsPlayer(Instigator);
	const bool bIsMonster = UNeonBlueprintFunctionLibrary::IsMonster(Target);

	if (!bIsPlayer || !bIsMonster) return FGameplayTagContainer();

	const UNeonGameplayGlobalGameSetting* GlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!GlobalGameSetting) return FGameplayTagContainer();

	// 检查玩家是否激活消音技能
	if (!LyraASC->HasMatchingGameplayTag(GlobalGameSetting->StatusTag_Active_GhostTrigger)) return
		FGameplayTagContainer();

	FGameplayTagContainer GhostTriggerAdditionalDamageTagContainer;
	// 计算玩家与怪物的距离
	float Distance = FVector::Dist(Instigator->GetActorLocation(), Target->GetActorLocation());
	float AlertSuppressionDistance, ThreatImmunityDistance;
	UNeonAbilitySystemBlueprintLibrary::GetGhostTriggerConfig(LyraASC, AlertSuppressionDistance,
	                                                          ThreatImmunityDistance);
	if (Distance > ThreatImmunityDistance)
	{
		GhostTriggerAdditionalDamageTagContainer.AddTag(GlobalGameSetting->Event_Damage_SuppressThreat);
	}
	else if (Distance > AlertSuppressionDistance)
	{
		GhostTriggerAdditionalDamageTagContainer.AddTag(GlobalGameSetting->Event_Damage_SuppressAggroBroadcast);
	}

	return GhostTriggerAdditionalDamageTagContainer;
}

AActor* UNeonWeaponStateComponent::GetDamageInstigator()
{
	return GetOwner();
}

void UNeonWeaponStateComponent::SendSimulateBulletArrayToServer_Implementation(
	const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets)
{
	if (SimulateBullets.Num() <= 0) return;
	SendSimulateBulletArrayToClient(SimulateBullets);
	if (ALyraCharacter* Character = GetPawn<ALyraCharacter>())
	{
		Character->ForceNetUpdate();
	}
}

void UNeonWeaponStateComponent::StartSimulateBullet(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets)
{
	UNeonBulletManager* BulletManager = UNeonBulletManager::Get(this);
	if (!IsValid(BulletManager))
	{
		NEON_UE_LOG(nullptr,LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo BulletManager IsValid false"));
		return;
	}

	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	BulletManager->LaunchSimulateBullet(SimulateBullets, ShootWeaponInstance, this);
}

void UNeonWeaponStateComponent::UpdatePendingUploadSimulateBullets(float DeltaTime)
{
	if (WaitingUpdateFireBullets.Num() > 0)
	{
		SendSimulateBulletArrayToServer(WaitingUpdateFireBullets);
		WaitingUpdateFireBullets.Reset();
	}
}

void UNeonWeaponStateComponent::SendSimulateBulletArrayToClient_Implementation(
	const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets)
{
	if (!GetActiveEquipItemInstance())
	{
		return;
	}

	if (SimulateBullets.Num() <= 0) return;
	//change for turret
	ANeonCharacterBase* OwnerCharacter = GetPawn<ANeonCharacterBase>();

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(OwnerCharacter))
	{
		return;
	}

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
	{
		return;
	}
	
	StartSimulateBullet(SimulateBullets);

}

bool UNeonWeaponStateComponent::CheckServerShootValid(ALyraCharacter* Self, AActor* Target,
                                                      UNeonShootWeaponInstance* ShootWeaponInstance, FVector StartPos,
                                                      FVector EndPos)
{
	// 仅服务器用
	if (!IsValid(Self) || Self->GetLocalRole() != ROLE_Authority)
	{
		return false;
	}
	if (!IsValid(Target))
	{
		return false;
	}

	//TODO:跳弹每次跳弹点和上次跳弹点之间要进行校验 第一次跳弹要和角色之间进行校验 一次跳弹不通过吞整个子弹

	//TODO:分裂弹算射击距离不能算射击起始位置 而是要算分裂中心位置 到时候做的时候需要给能分裂的母弹 如果合法 得存储上ID和上报HIT的位置，分裂弹关联母弹ID 用HIT位置做射击起始校验

	// 射击起始距离容差
	const FVector SelfLoc = Self->GetActorLocation();
	float Dist = FVector::Dist(SelfLoc, StartPos);
	if (Dist > 500.0f) // 误差5米
	{
		return false;
	}

	//终点先不校验
	// const FVector TargetLoc = Target->GetActorLocation();
	// Dist = FVector::Dist(TargetLoc, EndPos);
	// if (Dist > 500.0f) //误差5米
	// {
	// 	return false;
	// }

	//射线检测
	TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore = ShootWeaponInstance->GetShootWeaponIgnoreActors(Self);

	FHitResult HitResult;
	UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(this, StartPos, EndPos, 0, false, HitResult,
	                                                          ActorsToIgnore);
	if (HitResult.bBlockingHit)
	{
		const float OriDist = FVector::Dist(StartPos, EndPos);
		if (!FMath::IsNearlyEqual(HitResult.Distance, OriDist, 1.0f)) // 忽略 1cm 的误差
		{
			//有东西阻挡
			return false;
		}
	}

	return true;
}

void UNeonWeaponStateComponent::ServerReloadDone(int32 ServerCurrentLeftBulletNum, int32 ServerNotifySpareBulletNum,
                                                 UNeonShootWeaponInstance* ShootWeaponInstance)
{
	OnReloadDoneAction(ServerCurrentLeftBulletNum, ServerNotifySpareBulletNum, ShootWeaponInstance);
	NotifyClientServerReloadOver(ServerCurrentLeftBulletNum, ServerNotifySpareBulletNum, ShootWeaponInstance);
	NotifySimulateOnReloadDone(ServerCurrentLeftBulletNum, ServerNotifySpareBulletNum, ShootWeaponInstance);
}

void UNeonWeaponStateComponent::NotifyClientClearMagazineFromChangeMagazineItemID_Implementation(
	UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (ShootWeaponInstance)
	{
		ShootWeaponInstance->SetLeftBulletNum(0);
		if (ALyraCharacter* Owner = Cast<ALyraCharacter>(ShootWeaponInstance->GetPawn()))
		{
			if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
			{
				if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(Owner))
				{
					WeaponSubsystem->OnServerNotifyClientClearMagazine.Broadcast(Owner, ShootWeaponInstance);
				}
			}
		}
	}
}

void UNeonWeaponStateComponent::NotifyClientMagazine_Implementation(UNeonShootWeaponInstance* ShootWeaponInstance,int MagazineNum)
{
	if (ShootWeaponInstance)
	{
		ShootWeaponInstance->SetLeftBulletNum(MagazineNum);
	}
}

int32 UNeonWeaponStateComponent::GetContinueShootCount()
{
	return ContinueShootCount;
}

bool UNeonWeaponStateComponent::GetIsContinueShootState(bool bIsAfterShoot)
{
	if (bIsAfterShoot && ContinueShootCount > 1)
	{
		if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsContinueShootState true"));
		}
		return true;
	}
	else if (!bIsAfterShoot && ContinueShootCount >= 1)
	{
		if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsContinueShootState true"));
		}
		return true;
	}

	if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsContinueShootState false"));
	}
	return false;
}

bool UNeonWeaponStateComponent::GetIsFirstShootState(bool bIsAfterShoot)
{
	if (!bIsAfterShoot && ContinueShootCount < 1)
	{
		if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsFirstShootState true"));
		}
		return true;
	}
	else if (bIsAfterShoot && ContinueShootCount <= 1)
	{
		if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsFirstShootState true"));
		}
		return true;
	}

	if (CvarShootWeaponSingleContinueShootLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("GetIsFirstShootState false"));
	}
	return false;
}

ANeonCharacterBase* UNeonWeaponStateComponent::GetCurrentAimTarget()
{
	return CurrentAimTarget.Get();
}

bool UNeonWeaponStateComponent::GetbIsPressFireBtn()
{
	return bIsPressFireBtn;
}

void UNeonWeaponStateComponent::ServerSetPickCardID_Implementation(int32 NewCardID)
{
	if (UNeonPickCardShootWeaponInstance* WeaponInstance = Cast<UNeonPickCardShootWeaponInstance>(GetActiveEquipItemInstance()))
	{
		WeaponInstance->SetCurCardID(NewCardID);
	}
}

void UNeonWeaponStateComponent::DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay,
                                             float& YL, float& YPos)
{
	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;
	DisplayDebugManager.SetDrawColor(FColor(255, 255, 0));
	DisplayDebugManager.DrawString(FString(TEXT("<<<< NeonWeapon >>>>")));
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	UNeonShootWeaponInstance* CurrentWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (IsValid(CurrentWeaponInstance))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
			CurrentWeaponInstance->GetWeaponData()))
		{
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Weapon Name: %s"), *ShootWeaponDataAsset->WeaponName.ToString()));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Weapon Is Firing?: %s"), GetIsFiring() ? TEXT("True") : TEXT("False")));
			DisplayDebugManager.DrawString(FString::Printf(TEXT("Base Damage: %f"), CurrentWeaponInstance->GetDamage()));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("LastBulletRealDamage: %f"), Debug_LastBulletRealDamage));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("DamageConfig: %s"), *CurrentWeaponInstance->GetCommonDamageConfig().ToString()));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Fire Interval %f"), ShootWeaponDataAsset->FireInterVal));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Fire Animation Rate %f"), CurrentWeaponInstance->GetFireMontageRate()));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Bullet Speed: %.2f"), ShootWeaponDataAsset->BulletLaunchSpeed));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Jump Bullet Speed: %.2f"), ShootWeaponDataAsset->JumpBulletStartSpeed));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Bullet Radius: %.2f"), ShootWeaponDataAsset->BulletRadius));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("GunHold Exit Delay: %.2f"), ShootWeaponDataAsset->GunHoldExitDelayTime));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Reload Duration: %.2f"), ShootWeaponDataAsset->ReloadTime));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Reload Mag In Time: %.2f"), ShootWeaponDataAsset->ReloadMagInTime));
			if (CurrentReticleWidget)
			{
				DisplayDebugManager.DrawString(
					FString::Printf(
						TEXT("CurrentReticleRaidus: %.2f"), CurrentReticleWidget->GetCurrentReticleRaidus()));
			}

			float MuzzleCameraAngle = 0.0f;
			if (CurrentWeaponInstance->GetMuzzleCameraAngle(OwnerCharacter, MuzzleCameraAngle))
			{
				DisplayDebugManager.DrawString(
					FString::Printf(TEXT("Muzzle vs Camera Angle: %.1f°"), MuzzleCameraAngle));
			}
			else
			{
				DisplayDebugManager.SetDrawColor(FColor::Red);
				DisplayDebugManager.DrawString(TEXT("Failed to calculate Muzzle-Camera Angle"));
			}


			if (UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(
				CurrentWeaponInstance))
			{
				if (ShootWeaponDataAsset->bIsStockpile)
				{
					DisplayDebugManager.DrawString(
						FString::Printf(TEXT("StockplieSpeed: %.2f"), ShootWeaponDataAsset->StockplieSpeed));
					DisplayDebugManager.DrawString(
						FString::Printf(
							TEXT("StockpileThroldValue: %.2f"), ShootWeaponDataAsset->StockpileThroldValue));
					DisplayDebugManager.DrawString(
						FString::Printf(TEXT("StockpileMaxValue: %.2f"), ShootWeaponDataAsset->StockpileMaxValue));
					DisplayDebugManager.DrawString(
						FString::Printf(TEXT("StockpileBoomValue: %.2f"), ShootWeaponDataAsset->StockpileBoomValue));
					DisplayDebugManager.DrawString(FString::Printf(
						TEXT("CurrentStockpilValue: %.2f"), StockpileWeaponInstance->GetCurrentStockpileValue()));
				}
			}

			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("CurrentMagazine ItemID: %d"), CurrentWeaponInstance->GetCurrentMagazineItemID()));
			DisplayDebugManager.DrawString(
				FString::Printf(
					TEXT("CurrentMagazine SpareBulletNum: %d"), CurrentWeaponInstance->GetSpareBulletNum()));
			DisplayDebugManager.DrawString(
				FString::Printf(TEXT("Backpack Bullet Box Details ----------------------------------------")));
			if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset =
				UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this))
			{
				if (ULyraInventoryManagerComponent* IMC = OwnerCharacter->GetInventoryManagerComponent())
				{
					TArray<int32> BulletLevelPriority = GlobalWeaponDataAsset->GetBulletLevelPriorityByType(
						ShootWeaponDataAsset->WeaponBulletType);
					for (int32 BulletLevelID : BulletLevelPriority)
					{
						int32 Count = IMC->GetTotalItemCountByConfigID(BulletLevelID);
						int32 Capcity = 0;
						int32 CapcityMax = 0;
						if (Count > 0)
						{
							ULyraInventoryItemInstance* LastItem = IMC->FindFirstItemStackByConfigID(BulletLevelID);
							if (LastItem)
							{
								if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<
									UNeonWeaponGlobalGameSetting>())
								{
									Capcity = LastItem->GetDuraitity();
									CapcityMax = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(LastItem->GetItemID());
								}
							}
						}
						DisplayDebugManager.DrawString(FString::Printf(
							TEXT("Bullet Level ID: %d, Count: %d, Capcity: %d, CapcityMax: %d"), BulletLevelID, Count,
							Capcity, CapcityMax));
					}
				}
			}
		}
	}
	else
	{
		DisplayDebugManager.SetDrawColor(FColor::Red);
		DisplayDebugManager.DrawString(TEXT("No Active Weapon"));
	}
}

void UNeonWeaponStateComponent::ClientSetDebugLastBulletRealDamage_Implementation(float LastBulletRealDamage)
{
	Debug_LastBulletRealDamage = LastBulletRealDamage;
	NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("WeaponLastBulletRealDamage %f"), LastBulletRealDamage);
}

void UNeonWeaponStateComponent::SetReitcleWidget(UNeonReticleWidgetBase* ReticleWidget)
{
	CurrentReticleWidget = ReticleWidget;
	RefreshCrosshairVisible();
}

void UNeonWeaponStateComponent::SetPersistentReticleWidget(UNeonPersistentReticleWidget* PersistentReticleWidget)
{
	CurrentPersistentReticleWidget = PersistentReticleWidget;
	RefreshCrosshairVisible();
}

void UNeonWeaponStateComponent::UpdateTaserReitcleWidget(float DeltaTime)
{
	auto* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return;

	auto* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
	if (!ShootWeaponData || !ShootWeaponData->bIsTaser) return;

	ANeonCharacterBase* OldTaserTarget = CurrentTaserTarget.Get();

	// Aim detect（允许 AimTraceDetect 内部更新 CurrentAimTarget）
	const bool bHasAim = AimTraceDetect(DeltaTime);
	if (bHasAim)
	{
		LastFrameIsAimTargetValid = true;
	}
	else
	{
		if (LastFrameIsAimTargetValid)
		{
			LastFrameIsAimTargetValid = false;
			CurrentAimTarget = nullptr;
		}
		// 失去瞄准通常应失去电击目标
		CurrentTaserTarget = nullptr;
	}

	// 只有 AimTarget 有效才计算距离
	if (bHasAim && CurrentAimTarget.IsValid())
	{
		if (auto* Character = Cast<ALyraCharacter>(GetOwner()))
		{
			const float Dist = FVector::Distance(Character->GetActorLocation(),
												 CurrentAimTarget->GetActorLocation());
			CurrentTaserTarget = (Dist < ShootWeaponData->FireSectorRadius) ? CurrentAimTarget : nullptr;
		}
		else
		{
			CurrentTaserTarget = nullptr;
		}
	}

	// 比较/广播用 TaserTarget
	if (CurrentTaserTarget.Get() != OldTaserTarget)
	{
		OnAimTargetChange.Broadcast(CurrentTaserTarget.Get());
	}
}



UNeonReticleWidgetBase* UNeonWeaponStateComponent::GetReitcleWidget()
{
	return CurrentReticleWidget;
}

void UNeonWeaponStateComponent::RefreshCrosshairVisible_Implementation()
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if (ShootWeaponDataAsset->bHiddenCrossHairWithOutAim)
	{
		if (OwnerCharacter -> GetNeonCharacterState().HasState(ENeonCharacterState::GunADS))
		{
			SetCurrentCrosshairVisible(true, EHiddenCrossHairSource::WithOutAim);
		}
		else
		{
			SetCurrentCrosshairVisible(false, EHiddenCrossHairSource::WithOutAim);
		}
	}
	else
	{
		SetCurrentCrosshairVisible(true, EHiddenCrossHairSource::WithOutAim);
	}

	if (OwnerCharacter -> GetNeonCharacterState().HasState(ENeonCharacterState::GunReload))
	{
		SetCurrentCrosshairVisible(false, EHiddenCrossHairSource::Reload);
	}
	else
	{
		SetCurrentCrosshairVisible(true, EHiddenCrossHairSource::Reload);
	}
}

void UNeonWeaponStateComponent::SetCurrentCrosshairVisible_Implementation(bool bVisible,
                                                                          EHiddenCrossHairSource HiddenSource)
{
	if (!CurrentReticleWidget)
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Warning, TEXT("CurrentReticleWidget is null."));
		return;
	}

	bool bHideSuccess = false;
	if (!bVisible)
	{
		bool bAlreadyInSet = false;
		HiddenCrossHairSources.Add(HiddenSource, &bAlreadyInSet);
		if (!bAlreadyInSet)
		{
			bHideSuccess = true;
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("Hide Crosshair requested by source: %s"), *UEnum::GetValueAsString(HiddenSource));
		}
	}
	else
	{
		bool bRemoved = HiddenCrossHairSources.Remove(HiddenSource) > 0;
		if (bRemoved)
		{
			NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("Show Crosshair requested by source: %s"), *UEnum::GetValueAsString(HiddenSource));
		}
	}

	// 根据当前隐藏来源数量，决定准心是否显示
	bool bShouldVisible = (HiddenCrossHairSources.Num() == 0);

	// 设置实际的显隐
	CurrentReticleWidget->SetVisibility(bShouldVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	//新增常驻准心
	if (CurrentPersistentReticleWidget)
	{
		bool bOnlyWithoutAim = false;
		if (HiddenCrossHairSources.Num() == 1)
		{
			EHiddenCrossHairSource FirstSource = *HiddenCrossHairSources.CreateConstIterator();
			if (FirstSource == EHiddenCrossHairSource::WithOutAim)
			{
				bOnlyWithoutAim = true;
			}
		}
		bool ShouldPersistentVisibile = bOnlyWithoutAim ? true : bShouldVisible;
		CurrentPersistentReticleWidget->SetVisibility(ShouldPersistentVisibile ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	
	if (CurrentReticleWidget -> GetVisibility() != ESlateVisibility::SelfHitTestInvisible && bHideSuccess)
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("Crosshair visibility changed to: %s (Hidden sources count: %d)"),
		bShouldVisible ? TEXT("Visible") : TEXT("Hidden"),HiddenCrossHairSources.Num());
	}
}

bool UNeonWeaponStateComponent::GetCurrentCrosshairVisible()
{
	if (!CurrentReticleWidget)
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Warning, TEXT("CurrentReticleWidget is null."));
		return false;
	}
	
	return CurrentReticleWidget -> GetVisibility() == ESlateVisibility::SelfHitTestInvisible;
}

void UNeonWeaponStateComponent::InputOperateCrossHair_Implementation(const float& DeltaYaw, const float& DeltaPitch)
{
	if (CurrentReticleWidget)
	{
		CurrentReticleWidget -> OnPlayerControllerInput(DeltaYaw, DeltaPitch);
	}
}

void UNeonWeaponStateComponent::NotifySimulateWeaponStockpileBoom_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	if (OwnerCharacter->GetLocalRole() != ROLE_SimulatedProxy)
	{
		return;
	}

	if (IsValid(WeaponInstance))
	{
		WeaponInstance->PlayBoomEffect();
		WeaponInstance->StopStockpile();
	}
}

void UNeonWeaponStateComponent::NotifyWeaponStockpileBoom_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	if (IsValid(WeaponInstance))
	{
		WeaponInstance->StockpileBoomInServer();
		NotifySimulateWeaponStockpileBoom(WeaponInstance);
	}
}

void UNeonWeaponStateComponent::NotifySimulateWeaponStopStockpile_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	if (OwnerCharacter->GetLocalRole() != ROLE_SimulatedProxy)
	{
		return;
	}

	if (IsValid(WeaponInstance))
	{
		WeaponInstance->StopStockpile();
	}
}

void UNeonWeaponStateComponent::NotifySimulateStartStockpile_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	if (OwnerCharacter->GetLocalRole() != ROLE_SimulatedProxy)
	{
		return;
	}

	if (IsValid(WeaponInstance))
	{
		WeaponInstance->StartStockpile();
	}
}

void UNeonWeaponStateComponent::NotifyWeaponStopStockpile_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	if (IsValid(WeaponInstance))
	{
		WeaponInstance->StopStockpile();
		NotifySimulateWeaponStopStockpile(WeaponInstance);
	}
}

void UNeonWeaponStateComponent::NotifyWeaponFireStockpile_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance, float StockpileValue, int32 ShootID)
{
	if (IsValid(WeaponInstance))
	{
		WeaponInstance->CompareClientAndSetFireStockpileValue(StockpileValue, ShootID);
		NotifySimulateWeaponStopStockpile(WeaponInstance);
	}
}

void UNeonWeaponStateComponent::NotifyWeaponStartStockpile_Implementation(
	UNeonShootStockpileWeaponInstance* WeaponInstance)
{
	if (IsValid(WeaponInstance))
	{
		WeaponInstance->StartStockpile();
		NotifySimulateStartStockpile(WeaponInstance);
	}
}

void UNeonWeaponStateComponent::ServerRocketHit_Implementation(UNeonShootWeaponInstance* Rocket)
{
	if (Rocket)
	{
		Rocket->ReportHitShoot(1);
	}
}

void UNeonWeaponStateComponent::TickDetectSimulateAndDSFireState_Implementation(float DeltaTime)
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset) return;

	//只有模拟端和DS才需要检测 并且在ListenServer的情况下Host端不检测
	bool bIsShouldDetect = UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(OwnerCharacter)
		|| UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(OwnerCharacter);

	//主端其实有这个检测也没问题 某次编辑器偶然断点发现 UEnhancedPlayerInput 在断点的时候没给Release
	//加个配置观察下真机情况 后续再决定要不要打开
	bIsShouldDetect = bIsShouldDetect || GlobalWeaponDataAsset->AutonomousProxEnableTickDetectFireState;

	if (bIsShouldDetect)
	{
		if (GetIsFiring())
		{
			SimulateAndDSDetectFireStateTimer += DeltaTime;
			UNeonShootWeaponInstance* ShootWeaponInstance = Cast<
				UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
			float ResetTime = 1.f;
			if (ShootWeaponInstance)
			{
				UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(
					ShootWeaponInstance->GetWeaponData());
				if (ShootWeaponData)
				{
					ResetTime = ShootWeaponInstance->GetFireInterval() + ShootWeaponData->
						SimulateFireStateCheckTimeThreshold;
				}
			}

			if (SimulateAndDSDetectFireStateTimer >= ResetTime)
			{
				SimulateAndDSDetectFireStateTimer = 0.f;
				SetIsFiring(false);
			}
		}
	}
}

void UNeonWeaponStateComponent::CheckCurrentWeaponIsEmptyBulletAndPlayEffect_Implementation()
{
	//卡弹表现
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetActiveEquipItemInstance());
	if (!ShootWeaponInstance) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
		ShootWeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	AActor* ShootWeaponActor = ShootWeaponInstance->GetShowActor();
	if (!ShootWeaponActor) return;
	if (ShootWeaponInstance->GetLeftBulletNum() <= 0 && ShootWeaponInstance->GetSpareBulletNum() <= 0)
	{
		//音效
		if (ShootWeaponDataAsset->NeonEmptyBulletShootSound)
		{
			UAkGameplayStatics::PostEvent(ShootWeaponDataAsset->NeonEmptyBulletShootSound, ShootWeaponActor, 0,
			                              FOnAkPostEventCallback());
		}
	}
}

void UNeonWeaponStateComponent::NotifyClientServerReloadOver_Implementation(
	int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum, UNeonShootWeaponInstance* ShootWeaponInstance)
{
	if (GetOwnerRole() == ROLE_AutonomousProxy)
	{
		OnReloadDoneAction(ServerNotifyLeftBulletNum, ServerNotifySpareBulletNum, ShootWeaponInstance);
	}
}

void UNeonWeaponStateComponent::MulticastHandleActualBulletUploadInfo_Implementation(
	const TArray<FShootWeaponBulletUploadInfo>& InUploadInfoList)
{
	if (InUploadInfoList.Num() <= 0) return;
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(OwnerCharacter))
	{
		return;
	}

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
	{
		return;
	}

	UNeonBulletManager* BulletManager = UNeonBulletManager::Get(this);
	if (!IsValid(BulletManager))
	{
		NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Error, TEXT("ServerHandleActualBulletUploadInfo BulletManager IsValid false"));
		return;
	}

	BulletManager->RemoveSimulateBulletWhenHit(InUploadInfoList, this);
}

float UNeonWeaponStateComponent::GetAnimTimePercent_Implementation()
{
	return 1.f;
}

void UNeonWeaponStateComponent::OnceShootNotify_Implementation()
{
	if (!GetActiveEquipItemInstance()) return;
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(ActiveEquipItemInstance.Get());
	if (!IsValid(ShootWeaponInstance)) return;

	OnWeaponShootAction(ShootWeaponInstance);
}

void UNeonWeaponStateComponent::SetActiveEquipItemInstance_Implementation(ULyraWeaponInstance* WeaponInstance)
{
	if (ActiveEquipItemInstance != WeaponInstance)
	{
		if (bIsFiring)
		{
			SetIsFiring(false);
		}
		OnWeaponChanged.Broadcast(ActiveEquipItemInstance.Get(), WeaponInstance);
	}
	ActiveEquipItemInstance = WeaponInstance;
	TryBindFireAction();
}

void UNeonWeaponStateComponent::SetIsFiring_Implementation(bool isFiring)
{
	if (!GetActiveEquipItemInstance()) return;
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(ActiveEquipItemInstance);
	if (!IsValid(ShootWeaponInstance)) return;

	if (isFiring && !bIsFiring)
	{
		OnWeaponFireAction(ShootWeaponInstance);
	}

	if (!isFiring && bIsFiring)
	{
		OnWeaponStopFireAction(ShootWeaponInstance);
	}

	if (bIsFiring != isFiring)
	{
		bIsFiring = isFiring;
		if (CVarWeaponFireLog.GetValueOnGameThread() > 0)
		{
			ALyraCharacter* OwnerCharacter = GetOwner<ALyraCharacter>();
			if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
			{
				NEON_UE_LOG(GetPawn<ANeonCharacterBase>(),LogNeonWeapon, Log, TEXT("Player[%s] Weapon[%s] FireState[%d]"),
				       GetPawn<APawn>()?*(GetPawn<APawn>()->GetName()):TEXT("NUll"),
				       ActiveEquipItemInstance.Get()?*(ActiveEquipItemInstance.Get()->GetName()):TEXT("NUll"),
				       bIsFiring);
			}
		}
	}
}

bool UNeonWeaponStateComponent::GetIsFiring_Implementation()
{
	return bIsFiring;
}
