// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonWeaponStateComponent.h"
#include "NiagaraComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonShootStockpileWeaponInstance::StockpileBoomInServer()
{
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;

	if (Owner -> GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
					
	FNeonDamageContext DamageContext;
	DamageContext.DamageCausersAddtional = this;
	DamageContext.DamageHitResult = FHitResult();
	DamageContext.Instigator = Owner;
	DamageContext.DamageCauser = GetShowActor();
	
	DamageContext.Damage =  GetDamage() * ShootWeaponDataAsset -> StockplieBoomSelfDamageRate;

	if (ALyraPlayerController* PlayerController = Cast<ALyraPlayerController>(Owner -> GetController()))
	{
		const FRotator ControllerRotation = PlayerController->GetControlRotation();
		const FVector ForwardVector = ControllerRotation.Vector();
		const FVector StartLocation = Owner->GetActorLocation();
		const FVector EndLocation = StartLocation + (ForwardVector * 1000.0f);
		DamageContext.DamageHitResult.Location = EndLocation;
	}
				
	DamageContext.DamageTypeTag = ShootWeaponDataAsset->DamageTypeTag;
	DamageContext.CommonDamageInfo = GetCommonDamageConfig();
	DamageContext.CommonDamageInfo.HitVal = ShootWeaponDataAsset->StockplieBoomSelfHitVal;
	UNeonHitCommon::ApplyDamage(Owner, DamageContext);

	StopStockpile();
}

FLinearColor UNeonShootStockpileWeaponInstance::CalculateStockpileColor(float InStockpileValue,
	const UNeonShootWeaponDataAsset* InShootWeaponDataAsset) const
{
	if (!InShootWeaponDataAsset) return FLinearColor::Yellow;
	
	if (InShootWeaponDataAsset->StockpileThroldValue <= 0.0f ||
	   InShootWeaponDataAsset->StockpileMaxValue <= InShootWeaponDataAsset->StockpileThroldValue ||
	   InShootWeaponDataAsset->StockpileBoomValue <= InShootWeaponDataAsset->StockpileMaxValue)
	{
		return InShootWeaponDataAsset->StockplieFXStartColor;
	}

	FLinearColor ResultColor;

	// 根据不同区间计算颜色
	if (InStockpileValue <= InShootWeaponDataAsset->StockpileThroldValue)
	{
		// 起始到阈值区间
		float Alpha = InStockpileValue / InShootWeaponDataAsset->StockpileThroldValue;
		ResultColor = FMath::Lerp(
			InShootWeaponDataAsset->StockplieFXStartColor,
			InShootWeaponDataAsset->StockplieFXStandardColor,
			Alpha
		);
	}
	else if (InStockpileValue <= InShootWeaponDataAsset->StockpileMaxValue)
	{
		// 阈值到最大值区间
		float Alpha = (InStockpileValue - InShootWeaponDataAsset->StockpileThroldValue) / 
					 (InShootWeaponDataAsset->StockpileMaxValue - InShootWeaponDataAsset->StockpileThroldValue);
		ResultColor = FMath::Lerp(
			InShootWeaponDataAsset->StockplieFXStandardColor,
			InShootWeaponDataAsset->StockplieFXMaxColor,
			Alpha
		);
	}
	else if (InStockpileValue <= InShootWeaponDataAsset->StockpileBoomValue)
	{
		// 最大值到爆炸值区间
		float Alpha = (InStockpileValue - InShootWeaponDataAsset->StockpileMaxValue) / 
					 (InShootWeaponDataAsset->StockpileBoomValue - InShootWeaponDataAsset->StockpileMaxValue);
		ResultColor = FMath::Lerp(
			InShootWeaponDataAsset->StockplieFXMaxColor,
			InShootWeaponDataAsset->StockplieFXBoomColor,
			Alpha
		);
	}
	else
	{
		// 超过爆炸值
		ResultColor = InShootWeaponDataAsset->StockplieFXBoomColor;
	}

	return ResultColor;
}

void UNeonShootStockpileWeaponInstance::ConfigureDelayTraceColor(UFXSystemComponent* FXComponent,const UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	Super::ConfigureDelayTraceColor(FXComponent,ShootWeaponDataAsset);
	if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(FXComponent))
	{
		if (ShootWeaponDataAsset && ShootWeaponDataAsset -> StockpileBoomValue > 0)
		{
			float targetValue = StockpileValue > 0.1f ? StockpileValue : LastStockpileValue;
			FLinearColor ResultColor = CalculateStockpileColor(targetValue, ShootWeaponDataAsset);
			NiagaraComponent->SetVariableLinearColor(ShootWeaponDataAsset->StockplieFXColorParamName, ResultColor);
		}
	}
}

float UNeonShootStockpileWeaponInstance::CaculateStockpileBulletRadius(float InStockpileValue, const UNeonShootWeaponDataAsset* InShootWeaponDataAsset) const
{
	if (!InShootWeaponDataAsset) return 0.f;
	
	if (InShootWeaponDataAsset->StockpileThroldValue <= 0.0f ||
	   InShootWeaponDataAsset->StockpileMaxValue <= InShootWeaponDataAsset->StockpileThroldValue ||
	   InShootWeaponDataAsset->StockpileBoomValue <= InShootWeaponDataAsset->StockpileMaxValue)
	{
		return 0.f;
	}

	if (InStockpileValue < InShootWeaponDataAsset->StockpileThroldValue)
	{
		return 0.f;
	}
	
	float ResultBulletRadius = 0.f;
	if (InStockpileValue <= InShootWeaponDataAsset->StockpileBoomValue)
	{
		// 最大值到爆炸值区间
		float Alpha = (InStockpileValue - InShootWeaponDataAsset->StockpileThroldValue) / 
					 (InShootWeaponDataAsset->StockpileBoomValue - InShootWeaponDataAsset->StockpileThroldValue);
		ResultBulletRadius = FMath::Lerp(
			InShootWeaponDataAsset->BulletRadius,
			InShootWeaponDataAsset->StockpileBulletMaxRadius,
			Alpha
		);
	}
	else
	{
		// 超过爆炸值
		ResultBulletRadius = InShootWeaponDataAsset->StockpileBulletMaxRadius;
	}

	return ResultBulletRadius;
}

float UNeonShootStockpileWeaponInstance::GetBulletRaidus()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	float BullRadius = CaculateStockpileBulletRadius(StockpileValue,ShootWeaponData);
	return BullRadius;
}

float UNeonShootStockpileWeaponInstance::GetDelayTraceScale()
{
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	float targetValue = StockpileValue > 0.1f ? StockpileValue : LastStockpileValue;
	float BullRadius = CaculateStockpileBulletRadius(targetValue,ShootWeaponData);
	return BullRadius;
}

void UNeonShootStockpileWeaponInstance::PlayBoomEffect_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	UWorld* World = GetWorld();
	if (!World) return;
	ANeonEquipmentShowActor* ShootWeaponActor = Cast<ANeonEquipmentShowActor>(GetShowActor());
	if (!ShootWeaponActor) return;
	USkeletalMeshComponent* WeaponMesh = ShootWeaponActor->GetShowSkeletalMesh();
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;
	
	if (IsValid(ShootWeaponDataAsset->StockplieBoomFX))
	{
		UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(ShootWeaponDataAsset->StockplieBoomFX,WeaponMesh,
		ShootWeaponDataAsset->FireSmokeSocketName,ShootWeaponDataAsset->StockplieBoomFXLifeTime);
	}

	//音效
	if (ShootWeaponDataAsset -> StockpileBoomSoundEvent)
	{
		PostWeaponSoundEvent(ShootWeaponDataAsset -> StockpileBoomSoundEvent);
	}
}

void UNeonShootStockpileWeaponInstance::TickStockpile_Implementation(float DeltaTime)
{
	if (!bIsStartStockpile) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (!ShootWeaponDataAsset -> bIsStockpile) return;

	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;

	if (StockpileValue > ShootWeaponDataAsset->StockpileMaxValue)
	{
		StockpileValue += ShootWeaponDataAsset -> StockplieOverMaxSpeed * DeltaTime;
	}else
	{
		StockpileValue += ShootWeaponDataAsset -> StockplieSpeed * DeltaTime;
	}
	
	FLinearColor ResultColor = CalculateStockpileColor(StockpileValue, ShootWeaponDataAsset);

	//生成蓄力特效
	if (StockpileValue > ShootWeaponDataAsset->StockpileThroldValue)
	{
		OnWeaponReachStockpileThrold.Broadcast();
		if (!StockpileFX)
		{
			if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
			{
				if (USkeletalMeshComponent* ShowMesh = ShowActor->GetShowSkeletalMesh())
				{
					if (ShootWeaponDataAsset->StockplieFX)
					{
						StockpileFX = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
							ShootWeaponDataAsset->StockplieFX, ShowMesh, ShootWeaponDataAsset->FireSocketName,
							ShootWeaponDataAsset->StockplieFXOffsetLocation,
							ShootWeaponDataAsset->StockplieFXOffsetRotation,
							EAttachLocation::KeepRelativeOffset, false);
					}
				}
			}
		}
	}

	//更新初始特效颜色
	if (StockpileStartFX)
	{
		if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(StockpileStartFX))
		{
			// 更新颜色
			NiagaraComponent->SetVariableLinearColor(ShootWeaponDataAsset->StockplieFXColorParamName, ResultColor);
		}
	}

	//刷新特效
	if (StockpileFX && ShootWeaponDataAsset -> StockpileBoomValue > 0)
	{
		if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(StockpileFX))
		{
			// 更新缩放
			float ScaleAlpha = FMath::Clamp(StockpileValue / ShootWeaponDataAsset->StockpileBoomValue, 0.0f, 1.0f);
			float TargetScale = FMath::Lerp(
				ShootWeaponDataAsset->StockplieFXScaleMin,
				ShootWeaponDataAsset->StockplieFXScaleMax,
				ScaleAlpha
			);
			NiagaraComponent->SetFloatParameter(ShootWeaponDataAsset->StockplieFXParamName, TargetScale);

			// 更新颜色
			NiagaraComponent->SetVariableLinearColor(ShootWeaponDataAsset->StockplieFXColorParamName, ResultColor);
		}
	}
	
	
	//最大提示音
	if (!bIsAlreadyPlayMaxStockpileSoundEvent && StockpileValue >= ShootWeaponDataAsset -> StockpileMaxValue)
	{
		bIsAlreadyPlayMaxStockpileSoundEvent = true;
		if (ShootWeaponDataAsset -> StockpileMaxSoundEvent)
		{
			PostWeaponSoundEvent(ShootWeaponDataAsset -> StockpileMaxSoundEvent);
		}
	}

	
	//过载检测
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		if (StockpileValue >= ShootWeaponDataAsset -> StockpileBoomValue)
		{
			if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
			{
				PlayBoomEffect();
				WeaponStateComponent -> NotifyWeaponStockpileBoom(this);
				OnWeaponBoom.Broadcast();
				StopStockpile();
			}
		}
	}

	if (CvarShootWepaonStcokpileDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("CurrentStockpile[%f]"),StockpileValue);
	}
}

void UNeonShootStockpileWeaponInstance::CompareClientAndSetFireStockpileValue(float ClientValue,int32 ReportShootID)
{
	if (!bIsStartStockpile) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (!ShootWeaponDataAsset -> bIsStockpile) return;

	if (FMath::Abs(ClientValue -StockpileValue) > ShootWeaponDataAsset -> StockpileCheckDiff)
	{
		FireStockpileValueMap.Add(ReportShootID,StockpileValue);
	}
	else
	{
		FireStockpileValueMap.Add(ReportShootID,ClientValue);
	}

	StopStockpile();
}

float UNeonShootStockpileWeaponInstance::GetFireStockpileValue(int32 CheckShootID)
{
	return FireStockpileValueMap.FindRef(CheckShootID);
}

void UNeonShootStockpileWeaponInstance::RemoveFireStockpileValue(int32 CheckShootID)
{
	FireStockpileValueMap.Remove(CheckShootID);
}

float UNeonShootStockpileWeaponInstance::GetCurrentStockpileValue()
{
	return StockpileValue;
}

void UNeonShootStockpileWeaponInstance::StopStockpile_Implementation()
{
	if (!bIsStartStockpile) return;

	//停止event
	if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData()))
	{
		if (ShootWeaponDataAsset -> StockpileCantFireStopSoundEvent && StockpileValue < ShootWeaponDataAsset -> StockpileThroldValue)
		{
			PostWeaponSoundEvent(ShootWeaponDataAsset -> StockpileCantFireStopSoundEvent);
		}
		
		if (ShootWeaponDataAsset -> StopStockpileSoundEvent)
		{
			PostWeaponSoundEvent(ShootWeaponDataAsset -> StopStockpileSoundEvent);
		}
	}
	
	bIsStartStockpile = false;
	LastStockpileValue = StockpileValue;
	StockpileValue = 0.f;
	bIsAlreadyPlayMaxStockpileSoundEvent = false;

	//移除蓄力特效
	if (StockpileFX)
	{
		UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(StockpileFX,5.0f);
		StockpileFX = nullptr;
	}
	
	if (StockpileStartFX)
	{
		UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(StockpileStartFX,5.0f);
		StockpileStartFX = nullptr;
	}

	if (ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn()))
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
		{
			if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
			{
				WeaponStateComponent -> NotifyWeaponStopStockpile(this);
			}
		}

		//蓄力开始CameraShake
		ALyraPlayerController* PC = Owner->GetLyraPlayerController();
		if (!PC || !PC->PlayerCameraManager)
		{
			return;
		}
		if (LastStockpileShake)
		{
			PC->PlayerCameraManager->StopCameraShake(LastStockpileShake);
		}
	}
	
	if (CvarShootWepaonStcokpileDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(GetPawn(),LogNeonWeapon, Log, TEXT("Stop CurrentStockpile[%f]"),StockpileValue);
	}
}

int32 UNeonShootStockpileWeaponInstance::GetAttackLevel(float CurrentStockpileValue)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponDataAsset) return 0;
	float RealStockPileValue = CurrentStockpileValue;
	if (RealStockPileValue < 0)
	{
		RealStockPileValue =  StockpileValue > 0.1f ? StockpileValue : LastStockpileValue;
	}

	if (RealStockPileValue >= ShootWeaponDataAsset -> StockpileMaxValue)
	{
		return ShootWeaponDataAsset -> StockplieMaxHitAttackLevel;
	}
	return GetCommonDamageConfig().AttackLevel;
}

void UNeonShootStockpileWeaponInstance::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickStockpile(DeltaSeconds);
}

void UNeonShootStockpileWeaponInstance::OnUnequipped()
{
	if (bIsStartStockpile)
	{
		StopStockpile();
	}
	Super::OnUnequipped();
}

void UNeonShootStockpileWeaponInstance::OnShoot()
{
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return;

	//目前只有模拟端需要 服务端会导致先stop而无法比对客户端上报蓄力值
	if (bIsStartStockpile && Owner -> GetLocalRole() == ROLE_SimulatedProxy)
	{
		StopStockpile();
	}
	Super::OnShoot();
}

bool UNeonShootStockpileWeaponInstance::ShootBulletInner()
{
	bool Result = Super::ShootBulletInner();

	if (Result)
	{
		if (UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent())
		{
			WeaponStateComponent -> NotifyWeaponFireStockpile(this,StockpileValue,ShootID);
		}
	
		StopStockpile();
	}
	
	return Result;
}

void UNeonShootStockpileWeaponInstance::StartStockpile_Implementation()
{
	if (bIsStartStockpile) return;
	
	ALyraCharacter* Owner = Cast<ALyraCharacter>(GetPawn());
	if (!Owner) return;
	
	UNeonWeaponStateComponent* WeaponStateComponent = GetWeaponStateComponent();
	if (!WeaponStateComponent) return;

	if (WeaponStateComponent -> GetActiveEquipItemInstance() != this)
	{
		return;
	}

	bIsStartStockpile = true;

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Owner))
	{
		WeaponStateComponent -> NotifyWeaponStartStockpile(this);
	}

	//挂载蓄力特效
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(Owner))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(GetWeaponData()))
		{
			//音效
			if (ShootWeaponDataAsset -> StartStockpileSoundEvent)
			{
				PostWeaponSoundEvent(ShootWeaponDataAsset -> StartStockpileSoundEvent);
			}
			
			//生成蓄力特效
			if (!StockpileStartFX)
			{
				if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
				{
					if (USkeletalMeshComponent* ShowMesh = ShowActor -> GetShowSkeletalMesh())
					{
						if (ShootWeaponDataAsset -> StockplieStartFX)
						{
							StockpileStartFX = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
							ShootWeaponDataAsset -> StockplieStartFX, ShowMesh, ShootWeaponDataAsset -> FireSocketName,
							ShootWeaponDataAsset -> StockplieStartFXOffsetLocation, ShootWeaponDataAsset -> StockplieStartFXOffsetRotation,
							EAttachLocation::KeepRelativeOffset, false);
						}
					}
				}
			}

			//蓄力开始CameraShake
			ALyraPlayerController* PC = Owner->GetLyraPlayerController();
			if (!PC || !PC->PlayerCameraManager)
			{
				return;
			}
			if (LastStockpileShake)
			{
				PC->PlayerCameraManager->StopCameraShake(LastStockpileShake);
			}
			if (ShootWeaponDataAsset->NeonStockpileCameraShake)
			{
				LastStockpileShake = PC->PlayerCameraManager->StartCameraShake(ShootWeaponDataAsset->NeonStockpileCameraShake);
			}
			
		}
	}
}
