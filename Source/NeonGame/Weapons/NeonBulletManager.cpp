// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBulletManager.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonShootWeaponInstance.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateSkill/Homing/NeonSkillHomingArea.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Engine/HitResult.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Tools/NeonLogSetting.h"


void FNeonShootWeaponActualBullet::Tick(UWorld* World, float DeltaTime, UNeonBulletManager* BulletManager,
                                        bool& bNeedRemove)
{
	const int32 CurFrameCount = GFrameCounter;

	if (!World)
	{
		return;
	}

	if (!BulletManager)
	{
		bNeedRemove = true;
		return;
	}

	if (!OwnerCharacter.Get())
	{
		bNeedRemove = true;
		return;
	}

	if (!Weapon.IsValid())
	{
		bNeedRemove = true;
		return;
	}

	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
	if (!ShootWeaponData)
	{
		bNeedRemove = true;
		return;
	}

	//同帧跳过
	if (ShootWeaponData->JumpCreateFrameTick)
	{
		if (CreateFrameNum == CurFrameCount)
		{
			return;
		}
	}

	bool bOutOfDist = false;
	FVector oldPos = Pos;
	PhysicsMove(World, DeltaTime, bOutOfDist);

	bNeedRemove = false;
	bool bIsJumpBullet = false;
    bool bIsPenetrate = false;
	bool bIsIgnoreHomingArea = false;
	FHitResult HitResult;

	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		if (UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(World, oldPos, Pos,
		                                                              BulletRadius, false, HitResult, MoveIgnoreActors))
		{
			WhenHit(World, BulletManager, HitResult, CurFrameCount, bIsJumpBullet, bIsPenetrate,bIsIgnoreHomingArea);
			if (!bIsJumpBullet && !bIsPenetrate && !bIsIgnoreHomingArea) bNeedRemove = true;
			if (FlyDist < MaxFlyDist)
			{
				if (bIsPenetrate) bOutOfDist = false;
			}
	}
	}

	if (bOutOfDist && !bIsJumpBullet /*跳弹当帧不进行飞出距离结算*/)
	{
		bNeedRemove = true;

		//Add Empty Data For Use Server BulletNum
		FShootWeaponBulletUploadInfo ActualBulletUploadInfo;
		ActualBulletUploadInfo.ShootID = ShootID;
		ActualBulletUploadInfo.StartPos = StartPos;
		ActualBulletUploadInfo.StartVel = StartVel;
		ActualBulletUploadInfo.FinalPos = Pos;
		ActualBulletUploadInfo.JumpPos = JumpPos;
		ActualBulletUploadInfo.OwnWeaponInstance = Weapon;
		ActualBulletUploadInfo.bIsSplitBullet = bIsSplitBullet;
		BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
	}

	if (bNeedRemove)
	{
		//如果是延迟激光特效
		if (ShootWeaponData->bDelayTraceLaserTailFX)
		{
			Weapon->PlayDelayTraceTailEffect(JumpPos, FRotator::ZeroRotator, Pos, ShootWeaponData);
		}

		//检查是否具备分裂能力
		if (ShootWeaponData->bIsSplit && !bIsSplitBullet)
		{
			FNeonShootWeaponPendingSplitBulletInfo SplitBulletInfo;
			SplitBulletInfo.OwnerWeaponInstance = Weapon;
			SplitBulletInfo.MotherShooID = ShootID;
			SplitBulletInfo.SplitPos = Pos;
			if (HitResult.bBlockingHit)
			{
				SplitBulletInfo.HitNormalDir = HitResult.ImpactNormal;
	}
			BulletManager->AddBulletPendingSplitInfo(SplitBulletInfo);
		}
	}
	if (ParticleSystem)
	{
		const FVector EffectOldPos = ParticleSystem->GetComponentLocation();
		if (bNeedRemove)
		{
			ParticleSystem->SetWorldLocation(Pos);
			BulletManager->AddBulletFXToPendingDelete(ParticleSystem, CurFrameCount, ShootWeaponData,
			                                          HitResult.bBlockingHit);
		}
		else
		{
			const float timeT = FMath::Clamp(1.0f - FlyTime / LerpTime, 0.0f, 1.0f);
			FVector offset = ParticleOffset * timeT;
			ParticleSystem->SetWorldLocation(Pos + offset);
			ParticleSystem->SetWorldRotation(UKismetMathLibrary::MakeRotFromX(Vel));
		}
		

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CvarShootWeaponDrawBulletEffectLine.GetValueOnGameThread() > 0 && !bNeedRemove && IsValid(ParticleSystem)) // 显示弹道轨迹
		{
			const FVector EffectNewPos = ParticleSystem->GetComponentLocation();
			DrawDebugLine(World, EffectOldPos, EffectNewPos, FColor::Blue, false, 1, 0, 5.0f);
		}
#endif
	}
	

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CvarShootWeaponDrawBulletLine.GetValueOnGameThread() > 0) // 显示子弹轨迹
	{
		DrawDebugLine(World, oldPos, Pos, FColor::Red, false, 1, 0, 5.0f);
		if (BulletRadius > 0.f)
		{
			DrawDebugSphere(World, oldPos, BulletRadius, 12, FColor::Yellow, false, 1, 0, 2.0f);
			DrawDebugSphere(World, Pos, BulletRadius, 12, FColor::Yellow, false, 1, 0, 2.0f);
			DrawDebugCylinder(World, oldPos, Pos, BulletRadius, 12, FColor::Yellow, false, 1, 0, 2.0f);
		}
	}
#endif
}

void FNeonShootWeaponActualBullet::WhenHit(UWorld* World, UNeonBulletManager* BulletManager, FHitResult& HitResult,
                                           uint64 CurFrameCount, bool& bIsJumpBullet, bool& bIsPenerate,bool& bIsIgnoreHomingArea)
{
	bIsJumpBullet = false;
	bIsPenerate = false;
	bIsIgnoreHomingArea = false;

	if (!Weapon.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
	if (!ShootWeaponDataAsset) return;	

	UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(World);
	if (!GlobalWeaponSubsystem) return;

	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = GlobalWeaponSubsystem->GetNeonGlobalWeaponData();
	if (!GlobalWeaponDataAsset) return;
	
	
	FWeaponHitInfoData HitInfoData = FShootWeaponBulletUploadInfo::MakeWeaponHitInfoDataFromHitResult(HitResult);
	FlyDist -= (Pos - HitResult.ImpactPoint).Size();
	Pos = HitResult.ImpactPoint;

	// AutoHomingArea Begin: 自动索敌区域代码插入点
	bool bIsHomingArea = false;
	if (auto HomingArea = Cast<ANeonSkillHomingArea>(HitResult.GetActor()))
	{
		// 尝试子弹到脉冲的转换, 若转换失败, 应当继续保持子弹原有的机制
		if (HomingArea->ApplyBulletToPulse(HitResult,Weapon->GetOwningItemID()))
		{
			bIsHomingArea = true;
		}
		else
		{
			MoveIgnoreActors.Add(HitInfoData.Actor);
			bIsIgnoreHomingArea = true;
			return;
		}
	}

	//信息赋值
	FShootWeaponBulletUploadInfo ActualBulletUploadInfo;
	ActualBulletUploadInfo.ShootID = ShootID;
	ActualBulletUploadInfo.StartPos = StartPos;
	ActualBulletUploadInfo.StartVel = StartVel;
	ActualBulletUploadInfo.FinalPos = Pos;
	ActualBulletUploadInfo.JumpPos = JumpPos;
	ActualBulletUploadInfo.Vel = Vel;
	ActualBulletUploadInfo.OwnWeaponInstance = Weapon;
	ActualBulletUploadInfo.HitInfoData = HitInfoData;
	ActualBulletUploadInfo.HitType = EBulletUploadHitType::Normal;
	ActualBulletUploadInfo.bIsSplitBullet = bIsSplitBullet;

	int32 CurrentWeaponMagzineItemID = Weapon->GetCurrentMagazineItemID();
	
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(HitInfoData.Actor))
	{
		
		float AttackLevel = Weapon->GetCommonDamageConfig().AttackLevel;
		if (UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<
			UNeonShootStockpileWeaponInstance>(Weapon))
		{
			AttackLevel = StockpileWeaponInstance->GetAttackLevel();
		}
		if (GlobalWeaponDataAsset->BulletLevelConfig.Contains(CurrentWeaponMagzineItemID))
		{
			AttackLevel += GlobalWeaponDataAsset->BulletLevelConfig[CurrentWeaponMagzineItemID].AttackLevelAdd;
		}
		bIsJumpBullet = !DamageableTarget->IsBodyPartCanBePenetrate(AttackLevel, HitInfoData.BoneName);
	}

	//判断是否会跳子弹
	if (bIsJumpBullet)
	{
		//无论block还是jump 都需要先得出反弹方向用于表现特效
		FVector ReflectDirection = FMath::GetReflectionVector(Vel, HitResult.Normal);
		Vel = ReflectDirection.GetSafeNormal() * ShootWeaponDataAsset->JumpBulletStartSpeed;
		
		//无法被穿透
		//超过跳的次数 Block
		if (CurJumpCount >= ShootWeaponDataAsset->JumpBulletJumpCount)
		{
			ActualBulletUploadInfo.HitType = EBulletUploadHitType::Block;
			BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
			bIsJumpBullet = false;
			
			UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(World, ShootWeaponDataAsset->BlockBulletHitFx,
															  Pos, Vel.Rotation(), ShootWeaponDataAsset->BlockBulletHitFxLifeTime, ShootWeaponDataAsset->BlockBulletHitFxDelayReleaseTime);
			GlobalWeaponSubsystem->PlayBlockBulletSound(Pos);
			
			if (WeaponStateComponent.IsValid() && Weapon.IsValid())
			{
				WeaponStateComponent->OnWeaponBlockBulletAction(Weapon.Get());
			}
			return;
		}

		// 跳弹
		CurJumpCount++;
		FlyDist = 0.f;
		MaxFlyDist = ShootWeaponDataAsset->JumpBulletMaxFlyDistance;
		
		//Update MoveIgnoreActors
		if (LastJumpBulletActor.IsValid())
		{
			MoveIgnoreActors.Remove(LastJumpBulletActor);
		}
		MoveIgnoreActors.Add(HitInfoData.Actor);
		LastJumpBulletActor = HitInfoData.Actor;
		ActualBulletUploadInfo.HitType = EBulletUploadHitType::Jump;
		ActualBulletUploadInfo.FinalPos = Pos;
		ActualBulletUploadInfo.Vel = Vel;
		ActualBulletUploadInfo.JumpPos = JumpPos;
		BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
		if (WeaponStateComponent.IsValid() && Weapon.IsValid())
		{
			WeaponStateComponent->OnWeaponJumpBulletAction(Weapon.Get(), HitResult);
		}
		UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(World, ShootWeaponDataAsset->JumpBulletHitFx,
		                                                          Pos, Vel.Rotation(), ShootWeaponDataAsset->JumpBulletHitFxLifeTime, ShootWeaponDataAsset->JumpBulletHitFxDelayReleaseTime);
		GlobalWeaponSubsystem->PlayJumpBulletSound(HitResult, ShootWeaponDataAsset,1,true,bIsSplitBullet);
		
		GlobalWeaponSubsystem->PlayJumpBulletHeroSound(OwnerCharacter.Get());

		if (Weapon.IsValid() && ShootWeaponDataAsset->JumpBulletTraceLineFx)
		{
			ParticleSystem = Weapon->ChangeBulletEffectToJumpBulletEffect(ParticleSystem, ShootWeaponDataAsset);
		}

		//延迟激光特效
		if (Weapon.IsValid() && ShootWeaponDataAsset->bDelayTraceLaserTailFX)
		{
			Weapon->PlayDelayTraceTailEffect(JumpPos, FRotator::ZeroRotator,
			Pos, ShootWeaponDataAsset);
		}

		//更新跳弹位置
		JumpPos = Pos;

		return;
	}

	//GenerateHitEffect
	GlobalWeaponSubsystem->PlayImpactEffects(HitResult, ShootWeaponDataAsset,1,true,bIsSplitBullet);
	//GenerateAdditionalEffect
	Weapon->PlayAddtionalHitEffect(HitResult.Location, UKismetMathLibrary::MakeRotFromZ(HitResult.Normal),
	                               ShootWeaponDataAsset, bIsSplitBullet);
	

	// AutoHomingArea Begin: 自动索敌区域代码插入点
	if (bIsHomingArea)
	{
		ActualBulletUploadInfo.HitType = EBulletUploadHitType::Block;
		BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
		return;
	}
	// AutoHomingArea End

	//穿透检测
	if (Weapon.IsValid() && CurLeftPenerateCount > 0)
	{
		CurLeftPenerateCount -= Weapon->GetActorPenerateCount(HitInfoData.Actor.Get(), CurLeftPenerateCount);
		if (CurLeftPenerateCount >= 0)
		{
			ActualBulletUploadInfo.HitType = EBulletUploadHitType::Penetrate;
			MoveIgnoreActors.Add(HitInfoData.Actor);
			bIsPenerate	= true;
		}
	}

	if (CvarShootWeaponBulletLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log,
		       TEXT("NeonShootWeapon  BulletHit  HitActor{%s}  HitComp{%s}  BoneName{%s}  Location{%s}  Item{%d}"),
					*(HitInfoData.Actor.IsValid() ? HitInfoData.Actor->GetName() : TEXT("Null")),
					*(HitResult.Component.IsValid() ? HitResult.Component->GetName() : TEXT("Null")),
					*HitResult.BoneName.ToString(),
					*HitResult.ImpactPoint.ToString(),
					HitResult.Item);
	}

	if (IsValid(HitInfoData.Actor.Get()) && (HitInfoData.Actor->GetRemoteRole() == ENetRole::ROLE_None))
	{
		//客户端本地生成对象

		BulletManager->ApplyWeaponDamageToLocalActor(
			HitInfoData.Actor.Get(),
			Weapon.Get(),
			ShootWeaponDataAsset,
			HitResult,
			1.0f);

		ActualBulletUploadInfo.HitType = bIsPenerate ? EBulletUploadHitType::Penetrate : EBulletUploadHitType::Block;
		BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
		return;
	}

	if (WeaponStateComponent.IsValid())
	{
		UNeonBlueprintFunctionLibrary::NeonShootWeaponHitNotify(WeaponStateComponent.Get(), Weapon.Get(),
		                                                        HitResult.GetActor());
	}

	if (!bIsSplitBullet && Weapon->GetIsCanDamageMulti() && Weapon ->GetMultiDamageRadius() > 0)
	{
		TArray<FHitResult> MultiHitResults;

		TArray<TWeakObjectPtr<const AActor>> IgnoreActors = Weapon->GetShootWeaponIgnoreActors(Cast<ALyraCharacter>(OwnerCharacter.Get()),false);
		//策划后面改主意了直击和范围伤害都要吃
		//IgnoreActors.Add(HitInfoData.Actor);

		//播放特效
		Weapon -> GenerateDamageMultiBoomEffect(Pos);

		FVector SphereCenter = Pos;
		FVector SphereEnd = SphereCenter + FVector(0.01f, 0.0f, 0.0f); // 轻微偏移，避免Sweep无效

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (CvarShootWeaponDrawBulletMultiDamageSphere.GetValueOnGameThread() > 0) // 显示子弹轨迹
		{
			// 绘制范围检测球
			DrawDebugSphere(World, Pos, Weapon -> GetMultiDamageRadius(),
			                32,
			                FColor::Green,
			                false,
			                1.5f,
			                0,
			                2.0f
			);
		}
#endif

		UNeonBlueprintFunctionLibrary::NeonShootWeaponMultiTrace(
			World,
			SphereCenter,
			SphereEnd,
			Weapon -> GetMultiDamageRadius(),
			false,
			MultiHitResults,
			IgnoreActors);

		// 遍历所有命中结果，做范围伤害
		for (const FHitResult& Hit : MultiHitResults)
		{
			AActor* HitActor = Hit.GetActor();
			//策划后面改主意了直击和范围伤害都要吃
			//if (!HitActor || HitActor == HitInfoData.Actor)
			if (!HitActor)
			{
				continue;
			}
			
			INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(HitActor);
			if (!DamageableTarget) continue;

			if (IsValid(HitActor) && (HitActor->GetRemoteRole() == ENetRole::ROLE_None))
			{
				BulletManager->ApplyWeaponDamageToLocalActor(HitActor, Weapon.Get(), ShootWeaponDataAsset, Hit,
				                                            1.0f, true, Pos, Weapon -> GetMultiDamageRadius());
			}
			else
			{
				FWeaponHitInfoData MultiHitInfo =
					FShootWeaponBulletUploadInfo::MakeWeaponHitInfoDataFromHitResult(Hit);;
				ActualBulletUploadInfo.MultiHitInfoData.Add(MultiHitInfo);
			}
		}
	}

	BulletManager->AddBulletCacheUploadInfo(ActualBulletUploadInfo);
}

void FNeonShootWeaponActualBullet::SimulateTick(UWorld* World, float DeltaTime, UNeonBulletManager* BulletManager,
	bool& bNeedRemove)
{
	const int32 CurFrameCount = GFrameCounter;
	// 同帧跳过
	if (CreateFrameNum == CurFrameCount)
	{
		return;
	}

	if (!World)
	{
		return;
	}

	if (!BulletManager)
	{
		bNeedRemove = true;
		return;
	}

	if (!OwnerCharacter.Get())
	{
		bNeedRemove = true;
		return;
	}

	FVector OldPos = Pos;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr;
	if (Weapon.IsValid())
	{
		ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
	}

	bNeedRemove = false;
	bool bOutOfDist = false;
	//如果是AI射的子弹，并且有命中点，就直接追踪目标位置
	if (bIsTrack)
	{
		if (TrackTarget.Get() != nullptr)
		{
			USkeletalMeshComponent* SMC = TrackTarget.Get()->GetComponentByClass<USkeletalMeshComponent>();
			if (SMC)
			{
				TrackHitPos = SMC-> GetBoneLocation(TrackHitBoneName);
			}
			bool bReachedTarget = false;
			bool bNeedRemoveEffect = false;
			TrackMove(World, DeltaTime, bOutOfDist, bReachedTarget,bNeedRemoveEffect);
			if (bReachedTarget)
			{
				BulletManager->AddBulletCacheSimulateHitInfo(OwnerCharacter.Get(), ShootID, TrackHitPos);
			}
			if (bNeedRemoveEffect)
			{
				if (IsValid(ParticleSystem))
				{
					BulletManager->AddBulletFXToPendingDelete(ParticleSystem, CurFrameCount, ShootWeaponDataAsset, true);
					ParticleSystem = nullptr;
				}
			}
		}
		else
		{
			bIsTrack = false;
			PhysicsMove(World, DeltaTime, bOutOfDist);
		}
	}
	else
	{
		PhysicsMove(World, DeltaTime, bOutOfDist);
	}
	if (bOutOfDist)
	{
		bNeedRemove = true;
	}

	FVector NewPos = Pos;
	TryPostWhizzSound(OldPos, NewPos);
	// if (IsValid(ParticleSystem))
	// {
	// 	ParticleSystem->SetWorldLocation(Pos);
	// 	ParticleSystem->SetWorldRotation(UKismetMathLibrary::MakeRotFromX(Vel));
	// }


	if (bNeedRemove)
	{
		if (IsValid(ParticleSystem))
		{
			BulletManager->AddBulletFXToPendingDelete(ParticleSystem, CurFrameCount, ShootWeaponDataAsset, false);
		}

		//延迟激光特特效播放检测
		if (Weapon.IsValid())
		{
			if (ShootWeaponDataAsset && ShootWeaponDataAsset->bDelayTraceLaserTailFX)
			{
				Weapon->PlayDelayTraceTailEffect(JumpPos, FRotator::ZeroRotator,
				                                 Pos, ShootWeaponDataAsset);
			}

			//分裂特效
			if (ShootWeaponDataAsset && ShootWeaponDataAsset->bIsSplit && !bIsSplitBullet)
			{
				Weapon->GenerateSplitEffect(Pos);
			}

			//范围爆炸特效
			if (ShootWeaponDataAsset && ShootWeaponDataAsset->bCanDamageMulti && !bIsSplitBullet)
			{
				Weapon->GenerateDamageMultiBoomEffect(Pos);
			}
		}
	}
	else
	{
		if (IsValid(ParticleSystem))
		{
			ParticleSystem->SetWorldLocation(Pos);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (CvarShootWeaponDrawBulletLine.GetValueOnGameThread() > 0)
			{
				DrawDebugSphere(Weapon->GetWorld(), Pos, 50.f, 12, FColor::Blue, false, 0.1f, 0, 1.0f);
			}
#endif
			
			ParticleSystem->SetWorldRotation(UKismetMathLibrary::MakeRotFromX(Vel));
		}
	}
}

void FNeonShootWeaponActualBullet::SimulateTrackHit(UWorld* World,FShootWeaponBulletUploadInfo& HitBulletInfo)
{
	if (World ==nullptr)
	{
		return;;
	}
	UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(World);
	if (!GlobalWeaponSubsystem) return;
	if (HitBulletInfo.OwnWeaponInstance.Get())
	{
		if (!HitBulletInfo.OwnWeaponInstance->GetWeaponData())
		{
			return;
		}
		GlobalWeaponSubsystem->PlayImpactEffects(HitBulletInfo,
		                                         Cast<UNeonShootWeaponDataAsset>(
			                                         HitBulletInfo.OwnWeaponInstance->GetWeaponData()), 1.f, false);
		HitBulletInfo.OwnWeaponInstance->PlayAddtionalHitEffect(HitBulletInfo.HitInfoData.Location,
		                                                        UKismetMathLibrary::MakeRotFromZ(
			                                                        HitBulletInfo.HitInfoData.Normal),
		                                                        Cast<UNeonShootWeaponDataAsset>(
			                                                        HitBulletInfo.OwnWeaponInstance->GetWeaponData()));
	}
}

void FNeonShootWeaponActualBullet::SimulateHitCycle(UNeonBulletManager* BulletManager)
{
	const int32 CurFrameCount = GFrameCounter;
	if (!BulletManager) return;
	if (ParticleSystem)
	{
		UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr;
		if (Weapon.IsValid())
		{
			ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
		}
		BulletManager->AddBulletFXToPendingDelete(ParticleSystem, CurFrameCount, ShootWeaponDataAsset, true);
	}

}

void FNeonShootWeaponActualBullet::PhysicsMove(UWorld* World, float DeltaTime, bool& bOutOfDist)
{
	if (!Weapon.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	const float gravityZ = World->GetGravityZ();
	const float timeSqr = DeltaTime * DeltaTime;
	bOutOfDist = false;
	const FVector oldPos = Pos;
	const FVector oldVel = Vel;

	// 计算新速度（考虑重力影响）
	// v = v0 + at
	FVector newVel = oldVel + FVector(0.0f, 0.0f, gravityZ * GravityScale * DeltaTime);

	//衰减曲线
	if (ShootWeaponDataAsset->VelocityFalloffCurve)
	{
		const float VelocityFalloff = ShootWeaponDataAsset->VelocityFalloffCurve->GetFloatValue(FlyDist);
		newVel = newVel * VelocityFalloff;
	}

	// 计算新位置（使用物理运动公式）
	// s = s0 + v0t + (1/2)at²
	FVector newPos = oldPos + oldVel * DeltaTime +
					 FVector(0.0f, 0.0f, 0.5f * gravityZ * GravityScale * timeSqr);

	{
		// 计算这一帧的移动距离
		const float PrevCalcDist = FVector::Distance(oldPos, newPos);

		// 检查是否超出最大飞行距离
		if ((PrevCalcDist + FlyDist) >= MaxFlyDist)
		{
			bOutOfDist = true;
			// 如果超出，裁剪到最大允许距离
			newPos = oldPos + (newPos - oldPos).GetClampedToMaxSize(
				FMath::Max(MaxFlyDist - FlyDist, 0.0f));
		}
		// 累加总飞行距离
		FlyDist += FVector::Distance(oldPos, newPos);
	}

	Pos = newPos;
	Vel = newVel;
	FlyTime += DeltaTime;
}

void FNeonShootWeaponActualBullet::TrackMove(UWorld* World, float DeltaTime, bool& bOutOfDist,bool& bReachedTarget,bool& bNeedRemoveEffect)
{
	// 初始化输出参数
	bReachedTarget = false;
	bOutOfDist = false;

	// 安全检查：世界上下文、武器数据、目标位置有效性
	if (!World || !Weapon.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Weapon->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (TrackHitPos.IsNearlyZero()) return; 

	const FVector OldPos = Pos; 
	const FVector OldVel = Vel;
	if (OldVel.Size() <= 0.0f) return; 
	float CurrentSpeed = OldVel.Size();

	FVector ToTarget = TrackHitPos - OldPos;
	const float DistToTarget = ToTarget.Size(); 
	
	if (DistToTarget <= BulletRadius) 
	{
		Pos = TrackHitPos;
		Vel = FVector::ZeroVector;
		bReachedTarget = true;
		return;
	}

	// 归一化方向（避免零向量）
	FVector Direction = ToTarget.GetSafeNormal();

	// 2. 计算这一帧的移动距离（速度 * 时间）
	const float MoveStep = CurrentSpeed * DeltaTime;

	// 3. 计算新位置（根据是否到达目标裁剪移动距离）
	FVector NewPos;
	//UE_LOG(ShootWeaponLog,Warning,TEXT("%f"),DistToTarget);
	if (ShootWeaponDataAsset->TrackBulletEffectRemoveLength > DistToTarget)
	{
		bNeedRemoveEffect = true;
	}
	if (MoveStep >= DistToTarget)
	{
		// 这一帧内可到达目标：直接移动到目标点
		NewPos = TrackHitPos;
		bReachedTarget = true;
		bNeedRemoveEffect = true;
		
		Vel = FVector::ZeroVector; // 到达后速度归零
	}
	else
	{
		// 未到达目标：按速度移动
		NewPos = OldPos + Direction * MoveStep;
		Vel = Direction * CurrentSpeed; // 更新速度向量（方向与移动方向一致）
	}

	//衰减曲线
	if (ShootWeaponDataAsset -> VelocityFalloffCurve)
	{
		const float VelocityFalloff = ShootWeaponDataAsset -> VelocityFalloffCurve -> GetFloatValue(FlyDist);
		Vel = Vel * VelocityFalloff;
	}


	const float CurrentMoveDist = FVector::Distance(OldPos, NewPos);
	if ((FlyDist + CurrentMoveDist) >= MaxFlyDist)
	{
		bOutOfDist = true;
		NewPos = OldPos + (NewPos - OldPos).GetClampedToMaxSize(FMath::Max(MaxFlyDist - FlyDist, 0.0f));
	}
	FlyDist += FVector::Distance(OldPos, NewPos);
	


	Pos = NewPos;
	FlyTime += DeltaTime;
}
void FNeonShootWeaponActualBullet::TryPostWhizzSound(FVector PostPos,FVector CurPos)
{
	if (bHadPostWhizzSound)
	{
		return;
	}
	if (!OwnerCharacter.IsValid()) return;

	ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(UGameplayStatics::GetPlayerCharacter(OwnerCharacter.Get(),0));
	if (!IsValid(CharacterBase))
	{
		return;
	}
	
	
	const FVector Cur2PostLine = PostPos - CurPos;
	const FVector Post2Character = CharacterBase->GetActorLocation() - CurPos;
	const float t = FVector::DotProduct(Post2Character, Cur2PostLine) / Cur2PostLine.SizeSquared();

	const FVector P = CurPos + t * Cur2PostLine;


	if (t > 0 && t< 1.f)
	{
		bHadPostWhizzSound = true;
		if (IsValid(Weapon.Get()))
		{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

			if (CvarShootWeaponDrawBulletLine.GetValueOnGameThread() > 0) // 显示声音播放位置
			{
				DrawDebugSphere(Weapon->GetWorld(), P, 5.f, 12, FColor::Yellow, false, 1, 0, 1.0f);
			}
#endif
			Weapon.Get()->CreateBulletWhizzSound(P,Vel.GetSafeNormal(),(P-CharacterBase->GetActorLocation()).Size());
		}
	}
}

void FNeonShootWeaponServerCacheBulletInfo::AddBulletNum(UNeonShootWeaponInstance* ShootWeapon, int32 Num,int32 PenetrateNum)
{
	if (IsValid(ShootWeapon))
	{
		auto& SingleBulletInfo = BulletNumMap.FindOrAdd(ShootWeapon);
		SingleBulletInfo.BulletNum += Num;
		SingleBulletInfo.BulletPenetrateNum +=	Num;
		SingleBulletInfo.BulletPenetrateBaseValue = PenetrateNum;
	}
}

TStatId UNeonBulletManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonBulletManager, STATGROUP_Tickables);
}

void UNeonBulletManager::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	ClearPendingDeleteParticle();

	//AutonomousProxy
	CacheUploadInfoList.Reset();
	for (auto It = ActualBullets.CreateIterator(); It; ++It)
	{
		bool bNeedRemove = false;
		It->Tick(World, DeltaTime, this, bNeedRemove);

		if (bNeedRemove)
		{
			It.RemoveCurrent();
		}
	}

	for (auto It = PendingSplitBulletList.CreateIterator(); It; ++It)
	{
		if (It->OwnerWeaponInstance.Get())
		{
			It->OwnerWeaponInstance->SplitBullet(It->MotherShooID, It->SplitPos, It->HitNormalDir);
		}
	}
	PendingSplitBulletList.Reset();

	if (!CacheUploadInfoList.IsEmpty())
	{
		if (AutonomousWeaponnStateComponent.IsValid())
		{
			AutonomousWeaponnStateComponent->ServerHandleActualBulletUploadInfo(CacheUploadInfoList);
		}
	}
	CacheSimulateHitInfoList.Reset();
	//Simulate
	for (auto It = AllCharacterSimluateBullets.CreateIterator(); It; ++It)
	{
		for (auto It2 = It->Value.BulletArray.CreateIterator(); It2; ++It2)
		{
			bool bNeedRemove = false;
			It2->SimulateTick(World, DeltaTime, this, bNeedRemove);
			if (bNeedRemove)
			{
				It2.RemoveCurrent();
			}
		}

		if (It->Value.BulletArray.IsEmpty())
		{
			It.RemoveCurrent();
		}
	}
	if (!CacheSimulateHitInfoList.IsEmpty())
	{
		for (auto It = CacheSimulateHitInfoList.CreateIterator();It; ++It)
		{
			UNeonWeaponStateComponent* WeaponStateComponent = It.Key()->FindComponentByClass<UNeonWeaponStateComponent>();
			RemoveSimulateBulletWhenHit(It.Value(),WeaponStateComponent);
			It. RemoveCurrent();
		}
			
	}
}

bool UNeonBulletManager::LaunchAutonomousBullet(FNeonShootWeaponActualBullet& Bullet,
                                                UNeonShootWeaponInstance* ShootWeapon,
                                                UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (!IsValid(ShootWeapon)) return false;
	if (!IsValid(WeaponStateComponent)) return false;

	ActualBullets.Add(Bullet);

	// add bullet to waiting update fire bullets
	FNeonShootWeaponUploadSimulateBullet WaitingUpdateFireBullet;
	WaitingUpdateFireBullet.ShootStart = Bullet.StartPos;
	WaitingUpdateFireBullet.ShootVelocity = Bullet.StartVel;
	WaitingUpdateFireBullet.ShootID = Bullet.ShootID;
	WaitingUpdateFireBullet.SegementShootCount = Bullet.SegementShootCount;
	WaitingUpdateFireBullet.HitDistance = Bullet.HitDistance;
	WaitingUpdateFireBullet.bIsSplitBullet = Bullet.bIsSplitBullet;
	WeaponStateComponent->WaitingUpdateFireBullets.Add(WaitingUpdateFireBullet);
	AutonomousWeaponnStateComponent = WeaponStateComponent;
	return true;
}

void UNeonBulletManager::ConstructActualBullet(FNeonShootWeaponActualBullet& ActualBullet,
                                               UNeonShootWeaponInstance* ShootWeapon,
                                               UNeonWeaponStateComponent* WeaponStateComponent,
                                               ALyraCharacter* TargetCharacter,
                                               bool bIgnoreSelf)
{
	if (!ShootWeapon) return;
	if (!TargetCharacter) return;
	if (!WeaponStateComponent) return;
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ShootWeapon->GetWeaponData());
	if (!ShootWeaponData) return;

	ActualBullet.GravityScale = ShootWeaponData->BulletGravityScale;
	ActualBullet.MaxFlyDist = ShootWeaponData->BulletMaxFlyDistance;
	ActualBullet.CurJumpCount = 0;
	ActualBullet.FlyTime = 0.0f;
	ActualBullet.FlyDist = 0.0f;
	ActualBullet.BulletRadius = ShootWeapon->GetBulletRaidus();
	ActualBullet.CreateFrameNum = GFrameCounter;
	ActualBullet.ParticleSystem = nullptr;
	ActualBullet.OwnerCharacter = TargetCharacter;
	ActualBullet.Weapon = ShootWeapon;
	ActualBullet.WeaponStateComponent = WeaponStateComponent;
	ActualBullet.MoveIgnoreActors.Append(ShootWeapon->GetShootWeaponIgnoreActors(TargetCharacter,bIgnoreSelf));
}

bool UNeonBulletManager::LaunchSimulateBullet(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets,
                                              UNeonShootWeaponInstance* ShootWeapon,
                                              UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (!IsValid(ShootWeapon)) return false;
	if (!IsValid(WeaponStateComponent)) return false;
	//changed for turret
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(WeaponStateComponent -> GetOwner());
	if (!IsValid(OwnerCharacter)) return false;
	UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ShootWeapon->GetWeaponData());
	if (!ShootWeaponData) return false;

	
	if (SimulateBullets.Num() > 0)
	{
		const FNeonShootWeaponUploadSimulateBullet& SimulateBullet = SimulateBullets[0];
		//分裂出来弹组 不触发
		if (!SimulateBullet.bIsSplitBullet)
		{
			if (OwnerCharacter->GetLocalRole() != ROLE_Authority && OwnerCharacter->GetLocalRole() != ROLE_AutonomousProxy)
			{
				WeaponStateComponent->OnceShootNotify();
			}
		}
		//分段开火最后一发表现触发
		if (ShootWeapon -> GetIsSegementFireLastShoot(SimulateBullet.SegementShootCount))
		{
			ShootWeapon -> SegementFireLastShoot();
		}
	}
	
	for (const FNeonShootWeaponUploadSimulateBullet& SimulateBullet : SimulateBullets)
	{
		FNeonShootWeaponActualSimulateBulletInfo& SimulateBulletInfo = AllCharacterSimluateBullets.FindOrAdd(
			OwnerCharacter);
		FNeonShootWeaponActualBullet SimulateActualBullet;
		SimulateActualBullet.ShootID = SimulateBullet.ShootID;
		SimulateActualBullet.bIsSplitBullet = SimulateBullet.bIsSplitBullet;
		FVector StartPos = SimulateBullet.ShootStart;
		FVector ShootVelocity = SimulateBullet.ShootVelocity;
		
		if (!SimulateBullet.bIsSplitBullet)
		{
			if (USkeletalMeshComponent* SkeletalMeshComponent = WeaponStateComponent->GetActiveShowSkeletalMesh())
			{
				if (ShootWeaponData->FireSocketName != NAME_None)
				{
					StartPos = SkeletalMeshComponent->GetSocketLocation(ShootWeaponData->FireSocketName);
				}
			}
		}
		
		//这里可能有同步的问题？子弹和目标同时生成，但是目标丢包了这里就会找不到目标
		if (SimulateBullet.TrackActor.Get() != nullptr)
		{
			SimulateActualBullet.bIsTrack = true;
			SimulateActualBullet.TrackTarget = SimulateBullet.TrackActor;
			SimulateActualBullet.TrackHitBoneName = SimulateBullet.TrackBoneName;
			USkeletalMeshComponent* SMC = SimulateActualBullet.TrackTarget.Get()->GetComponentByClass<USkeletalMeshComponent>();
			//命中骨骼网格
			if (SMC)
			{
				SimulateActualBullet.TrackHitPos = SMC-> GetBoneLocation(SimulateActualBullet.TrackHitBoneName);
				ShootVelocity =  SimulateBullet.ShootVelocity.Length() * (SimulateActualBullet.TrackHitPos - StartPos).GetSafeNormal();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)

				if (CvarAIShootWeaponDrawDebug.GetValueOnGameThread() > 0)
				{
					DrawDebugLine(GetWorld(),StartPos,SimulateActualBullet.TrackHitPos, FColor::Red, false, 1, 0, 5.0f);
				}
#endif
			}
			else
				//命中StaticMesh等
			{
				if (AllCharacterSimluateBullets.Contains(OwnerCharacter))
				{
					for(auto& hitInfo: AllCharacterSimluateBullets[OwnerCharacter].SimulationHitArray)
					{
						if (hitInfo.ShootID == SimulateBullet.ShootID)
						{
							SimulateActualBullet.TrackHitPos = hitInfo.HitInfoData.Location;
						}
					}
				}
			}
		}
		
		SimulateActualBullet.StartPos = StartPos;
		SimulateActualBullet.JumpPos = StartPos;
		SimulateActualBullet.StartVel = ShootVelocity;
		SimulateActualBullet.Pos = StartPos;
		SimulateActualBullet.Vel = ShootVelocity;
		SimulateActualBullet.HitDistance = SimulateBullet.HitDistance;
		SimulateActualBullet.GravityScale = ShootWeaponData->BulletGravityScale;
		SimulateActualBullet.MaxFlyDist = ShootWeaponData->BulletMaxFlyDistance;
		SimulateActualBullet.FlyTime = 0.0f;
		SimulateActualBullet.FlyDist = 0.0f;
		SimulateActualBullet.CreateFrameNum = GFrameCounter;
		SimulateActualBullet.ParticleSystem = nullptr;
		SimulateActualBullet.OwnerCharacter = OwnerCharacter;
		SimulateActualBullet.Weapon = ShootWeapon;
		SimulateActualBullet.WeaponStateComponent = WeaponStateComponent;
		if(UNeonBlueprintFunctionLibrary::IsClientOrStandalone(WeaponStateComponent))
		{
			if (!ShootWeaponData->bDelayTraceLaserTailFX)
			{
				SimulateActualBullet.ParticleSystem = ShootWeapon->CreateBulletEffect(
					SimulateActualBullet.StartPos, SimulateActualBullet.StartVel.GetSafeNormal(),
					ShootWeaponData->BulletEffectLerpTime,
					ShootWeaponData, SimulateActualBullet.HitDistance);
			}
		}
		SimulateBulletInfo.BulletArray.Add(SimulateActualBullet);
	}

	
	return true;
}



bool UNeonBulletManager::FillSimulateHit(ANeonCharacterBase* OwnerCharacter,
                                         const TArray<FShootWeaponBulletUploadInfo>& BulletUploadInfoArray)
{
	if (OwnerCharacter == nullptr)
	{
		return false;
	}
	FNeonShootWeaponActualSimulateBulletInfo& SimulateBulletInfo = AllCharacterSimluateBullets.FindOrAdd(OwnerCharacter);
	SimulateBulletInfo.SimulationHitArray.Append(BulletUploadInfoArray);
	return true;
}

void UNeonBulletManager::RemoveSimulateBulletWhenHit(const TArray<FShootWeaponBulletUploadInfo>& RemoveBulletInfo,
                                                     UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (!IsValid(WeaponStateComponent)) return;
	//changed for turret
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(WeaponStateComponent -> GetOwner());
	if (!IsValid(OwnerCharacter)) return;

	for (const FShootWeaponBulletUploadInfo& RemoveBullet : RemoveBulletInfo)
	{
		if (AllCharacterSimluateBullets.Contains(OwnerCharacter))
		{
			AllCharacterSimluateBullets[OwnerCharacter].BulletArray.RemoveAll([RemoveBullet,WeaponStateComponent,this]
			(FNeonShootWeaponActualBullet& Bullet)
				{
							if (Bullet.ShootID == RemoveBullet.ShootID)
							{
								if (RemoveBullet.HitType == EBulletUploadHitType::Jump)
								{
									Bullet.Vel = RemoveBullet.Vel;
									Bullet.Pos = RemoveBullet.FinalPos;
									//仅AI射出的子弹触发该逻辑。
									if (Bullet.bIsTrack)
									{
										FVector OriginalVel = Bullet.Vel;
										float OriginalSpeed = OriginalVel.Size();

										// 1. 找到反向的单位向量
										FVector ReverseDir = -OriginalVel.GetSafeNormal();

										// 2. 定义锥形半角（例如：想在 30 度角的锥形内随机）
										float ConeHalfAngleDegrees = 45.f;
										float ConeHalfAngleRadians = FMath::DegreesToRadians(ConeHalfAngleDegrees);

										// 3. 在锥形内随机获取一个新的单位向量
										// VRandCone 返回的是长度为 1 的单位向量
										FVector RandomDir = FMath::VRandCone(ReverseDir, ConeHalfAngleRadians);

										Bullet.Vel = RandomDir * OriginalSpeed;
									}
									if (UNeonShootWeaponInstance* Weapon = RemoveBullet.OwnWeaponInstance.Get())
									{
										if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<
											UNeonShootWeaponDataAsset>(
											Weapon->GetWeaponData()))
										{
											//change jump bullet fx
											if (Bullet.ParticleSystem)
											{
												Bullet.ParticleSystem = Weapon->ChangeBulletEffectToJumpBulletEffect(
													Bullet.ParticleSystem, ShootWeaponDataAsset);
											}
											else
											{
												if (Bullet.bIsTrack && !ShootWeaponDataAsset->bDelayTraceLaserTailFX)
												{
													Bullet.ParticleSystem = Weapon->CreateJumpBulletEffect(
														Bullet.Pos, Bullet.Vel.GetSafeNormal().Rotation(), ShootWeaponDataAsset);
												}
											}

											//delay tracer fx
											if (ShootWeaponDataAsset->bDelayTraceLaserTailFX)
											{
												Weapon->PlayDelayTraceTailEffect(
													RemoveBullet.JumpPos, FRotator::ZeroRotator,
													RemoveBullet.FinalPos, ShootWeaponDataAsset);
											}
										}
									}

									//update for tick
									Bullet.JumpPos = RemoveBullet.FinalPos;
									
									Bullet.bIsTrack = false;
									return false;
								}
								else if (RemoveBullet.HitType == EBulletUploadHitType::Penetrate)
								{
									return false;
								}
								else
								{
									Bullet.SimulateHitCycle(this);
									return true;
								}
							}
							return false;
					});

			//Generate Simulate Hit Effect
			if (RemoveBullet.HitType == EBulletUploadHitType::Normal || RemoveBullet.HitType ==
				EBulletUploadHitType::Penetrate)
			{
				if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(OwnerCharacter))
				{
					//GenerateAdditionalEffect
					if (RemoveBullet.OwnWeaponInstance.Get())
					{
						GlobalWeaponSubsystem->PlayImpactEffects(RemoveBullet,
						                                         Cast<UNeonShootWeaponDataAsset>(
							                                         RemoveBullet.OwnWeaponInstance->GetWeaponData()),
						                                         1.f, false);
						RemoveBullet.OwnWeaponInstance->PlayAddtionalHitEffect(RemoveBullet.HitInfoData.Location,
						                                                       UKismetMathLibrary::MakeRotFromZ(
							                                                       RemoveBullet.HitInfoData.Normal),
						                                                       Cast<UNeonShootWeaponDataAsset>(
							                                                       RemoveBullet.OwnWeaponInstance->
							                                                       GetWeaponData()),
							RemoveBullet.bIsSplitBullet);
					}

					if (RemoveBullet.HitType != EBulletUploadHitType::Penetrate)
					{
						if (UNeonShootWeaponInstance* Weapon = RemoveBullet.OwnWeaponInstance.Get())
						{
							if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
								Weapon->GetWeaponData()))
							{
								//延迟激光特特效播放检测
								if (ShootWeaponDataAsset->bDelayTraceLaserTailFX)
								{
									Weapon->PlayDelayTraceTailEffect(RemoveBullet.JumpPos, FRotator::ZeroRotator,
									RemoveBullet.FinalPos, ShootWeaponDataAsset);
								}

								//分裂弹分裂特效
								if (!RemoveBullet.bIsSplitBullet && ShootWeaponDataAsset -> bIsSplit)
								{
									Weapon -> GenerateSplitEffect(RemoveBullet.FinalPos);
								}

								//范围伤害特效
								if (!RemoveBullet.bIsSplitBullet && ShootWeaponDataAsset -> bCanDamageMulti)
								{
									Weapon -> GenerateDamageMultiBoomEffect(RemoveBullet.FinalPos);
								}
						}
					}
				}
			}
			}
			else
			{
				ULyraWeaponInstance* WeaponInstance = RemoveBullet.OwnWeaponInstance.Get();
				if (IsValid(WeaponInstance) && RemoveBullet.HitInfoData.Actor.IsValid())
				{
					UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(
						WeaponInstance->GetWeaponData());
					if (IsValid(ShootWeaponDataAsset))
					{
						TObjectPtr<UFXSystemAsset> HitFX = RemoveBullet.HitType == EBulletUploadHitType::Block
						? ShootWeaponDataAsset->BlockBulletHitFx : ShootWeaponDataAsset->JumpBulletHitFx;
						float LifeTime = RemoveBullet.HitType == EBulletUploadHitType::Block
						? ShootWeaponDataAsset->BlockBulletHitFxLifeTime : ShootWeaponDataAsset->JumpBulletHitFxLifeTime;
						float DelayReleaseTime = RemoveBullet.HitType == EBulletUploadHitType::Block
						? ShootWeaponDataAsset->BlockBulletHitFxDelayReleaseTime : ShootWeaponDataAsset->JumpBulletHitFxDelayReleaseTime;
						
						UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(
							OwnerCharacter, HitFX, RemoveBullet.HitInfoData.Location,
							RemoveBullet.Vel.Rotation(), LifeTime, DelayReleaseTime);
						
						if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(
							OwnerCharacter))
						{
							if (RemoveBullet.HitType == EBulletUploadHitType::Block)
							{
								GlobalWeaponSubsystem->PlayBlockBulletSound(RemoveBullet.HitInfoData.Location);
							}
							else
							{
								GlobalWeaponSubsystem->PlayJumpBulletSound(RemoveBullet,
																	 Cast<UNeonShootWeaponDataAsset>(
																		 RemoveBullet.OwnWeaponInstance->GetWeaponData()),
																	 1.f, false);
						}
					}
				}
			}
		}
	}
	}
}

void UNeonBulletManager::AddServerCacheBulletStructInnerFunc(
	TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo>& CacheBulletInfoMap, ALyraCharacter* Player,
	UNeonShootWeaponInstance* ShootWeapon, int32 Num, int32 PenetrateNum)
{
	FNeonShootWeaponServerCacheBulletInfo BulletInfo = CacheBulletInfoMap.FindRef(Player);
	BulletInfo.AddBulletNum(ShootWeapon, Num, PenetrateNum);
	CacheBulletInfoMap.Add(Player, BulletInfo);
}

bool UNeonBulletManager::UseServerCacheBulletStructInnerFunc(
	TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo>& CacheBulletInfoMap, ALyraCharacter* Player,
	UNeonShootWeaponInstance* ShootWeapon, int32 Num)
{
	if (!IsValid(Player) || !IsValid(ShootWeapon))
	{
		return false;
	}

	if (auto* PlayerInfo = CacheBulletInfoMap.Find(Player))
	{
		if (auto* BulletInfo = PlayerInfo->BulletNumMap.Find(ShootWeapon))
		{
			// 扣减子弹数量
			BulletInfo->BulletNum -= Num;

			// 检查子弹数量是否合法
			if (BulletInfo->BulletNum >= 0)
			{
				// 如果子弹数量为0，移除该武器记录
				if (BulletInfo->BulletNum == 0)
				{
					PlayerInfo->BulletNumMap.Remove(ShootWeapon);

					// 如果玩家没有任何武器记录，可以选择移除玩家记录
					if (PlayerInfo->BulletNumMap.Num() == 0)
					{
						CacheBulletInfoMap.Remove(Player);
					}
				}

				return true;
			}
			else
			{
				// 子弹数量非法，移除该武器记录
				PlayerInfo->BulletNumMap.Remove(ShootWeapon);

				// 如果玩家没有任何武器记录，移除玩家记录
				if (PlayerInfo->BulletNumMap.Num() == 0)
				{
					CacheBulletInfoMap.Remove(Player);
				}
			}
		}
	}

	return false;
}

void UNeonBulletManager::AddServerCacheSplitBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
	int32 Num, int32 PenetrateNum)
{
	AddServerCacheBulletStructInnerFunc(ServerCacheSplitBulletInfoMap, Player, ShootWeapon, Num, PenetrateNum);
}

bool UNeonBulletManager::UseServerCacheSplitBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
	int32 Num)
{
	return UseServerCacheBulletStructInnerFunc(ServerCacheSplitBulletInfoMap, Player, ShootWeapon, Num);
}

UNeonBulletManager* UNeonBulletManager::Get(const UObject* WorldContext)
{
	if (!IsValid(WorldContext))
	{
		return nullptr;
	}

	auto PlayWorld = WorldContext->GetWorld();
	if (!IsValid(PlayWorld))
	{
		return nullptr;
	}

	return PlayWorld->GetSubsystem<UNeonBulletManager>();
}

void UNeonBulletManager::AddServerCacheBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
                                                 int32 Num, int32 PenetrateNum)
{
	AddServerCacheBulletStructInnerFunc(ServerCacheBulletInfoMap, Player, ShootWeapon, Num, PenetrateNum);

	//分裂检测
	if (UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeapon->GetWeaponData()))
	{
		if (WeaponDataAsset->bIsSplit)
		{
			AddServerCacheSplitBulletNum(Player, ShootWeapon, WeaponDataAsset->SplitCount, 0);
		}
	}
}

bool UNeonBulletManager::UseServerCacheBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
	int32 Num)
{
	return UseServerCacheBulletStructInnerFunc(ServerCacheBulletInfoMap, Player, ShootWeapon, Num);
}

bool UNeonBulletManager::UseBulletPenetrateNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
                                               AActor* HitTargetActor, int32 BulletID)
{
	if (!IsValid(Player) || !IsValid(ShootWeapon))
	{
		return false;
	}


	if (auto* PlayerInfo = ServerCacheBulletInfoMap.Find(Player))
	{
		if (auto* BulletInfo = PlayerInfo->BulletNumMap.Find(ShootWeapon))
		{
			// 检查是否有子弹
			if (BulletInfo->BulletNum <= 0)
			{
				return false;
			}

			// 先查找是否有这颗子弹的已使用记录
			if (auto* UsedPenetrate = BulletInfo->UsedBulletPenetrateNum.Find(BulletID))
			{
				const int32 CurrentPenetrate = *UsedPenetrate;

				if (CurrentPenetrate <= 0)
				{
					return false;
				}

				const int32 NewPenetrate = CurrentPenetrate - ShootWeapon->GetActorPenerateCount(
					HitTargetActor, CurrentPenetrate);
				if (CurrentPenetrate >= 0 && NewPenetrate >= 0)
				{
					*UsedPenetrate = NewPenetrate;
					BulletInfo->BulletActualPenetrateCountMap.Add(BulletID,
					                                              BulletInfo->BulletActualPenetrateCountMap.FindRef(
						                                              BulletID) + 1);
					return true;
				}
				return false;
			}
			else
			{
				// 没有记录，使用新的穿透次数
				if (BulletInfo->BulletPenetrateNum > 0)
				{
					const int32 RemainingPenetrate = BulletInfo->BulletPenetrateBaseValue
						- ShootWeapon->GetActorPenerateCount(HitTargetActor, BulletInfo->BulletPenetrateBaseValue);
					if (RemainingPenetrate >= 0)
					{
						BulletInfo->UsedBulletPenetrateNum.Add(BulletID, RemainingPenetrate);
						BulletInfo->BulletPenetrateNum--;
						BulletInfo->BulletActualPenetrateCountMap.Add(BulletID,
						                                              BulletInfo->BulletActualPenetrateCountMap.FindRef(
							                                              BulletID) + 1);
						return true;
					}
				}
			}
		}
	}
	return false;
}

int32 UNeonBulletManager::GetCurrentBulletPenetrateActualActorNum(ALyraCharacter* Player,
	UNeonShootWeaponInstance* ShootWeapon, int32 BulletID)
{
	if (!IsValid(Player) || !IsValid(ShootWeapon))
	{
		return 0;
	}

	if (auto* PlayerInfo = ServerCacheBulletInfoMap.Find(Player))
	{
		if (auto* BulletInfo = PlayerInfo->BulletNumMap.Find(ShootWeapon))
		{
			if (auto* ActualCount = BulletInfo->BulletActualPenetrateCountMap.Find(BulletID))
			{
				return *ActualCount;
			}
		}
	}

	return 0;
}

void UNeonBulletManager::AddBulletFXToPendingDelete(UFXSystemComponent* ParticleSystem, uint64 CurFrameCount,
                                                    UNeonShootWeaponDataAsset* ShootWeaponDataAsset, bool BHit)
{
	if (ShootWeaponDataAsset && !ShootWeaponDataAsset->bIsBulletTailFxDelayOneFrameRemove)
	{
		CurFrameCount--;
	}
	FNeonShootWeaponPendingDeleteParticleInfo PendingDeleteParticleInfo;
	PendingDeleteParticleInfo.AddFrameCount = CurFrameCount;
	PendingDeleteParticleInfo.OwnerWeaponDataAsset = ShootWeaponDataAsset;
	PendingDeleteParticleInfo.bHit = BHit;
	PendingDeleteParticleList.Add(ParticleSystem, PendingDeleteParticleInfo);
	ClearPendingDeleteParticle();
}

void UNeonBulletManager::AddBulletCacheUploadInfo(FShootWeaponBulletUploadInfo& UploadInfo)
{
	CacheUploadInfoList.Add(UploadInfo);
}

void UNeonBulletManager::AddBulletCacheSimulateHitInfo(ANeonCharacterBase* Character,int32 ShootID,FVector& newHitPos)
{
	if (Character == nullptr){
		return;
	}
	if (AllCharacterSimluateBullets.Contains(Character))
	{
		for(auto& hitInfo: AllCharacterSimluateBullets[Character].SimulationHitArray)
		{
			if (hitInfo.ShootID == ShootID)
			{
				hitInfo.FinalPos = newHitPos;
				hitInfo.HitInfoData.Location = newHitPos;
				CacheSimulateHitInfoList.FindOrAdd(Character).Add(hitInfo);
			}
		}
	}
}

void UNeonBulletManager::AddBulletPendingSplitInfo(FNeonShootWeaponPendingSplitBulletInfo& SplitBulletInfo)
{
	PendingSplitBulletList.Add(SplitBulletInfo);
}

void UNeonBulletManager::ClearPendingDeleteParticle()
{
	PendingDeleteParticleList.Remove(nullptr);

	TArray<TObjectPtr<UFXSystemComponent>> allParticle;
	PendingDeleteParticleList.GetKeys(allParticle);
	if (allParticle.IsEmpty())
	{
		return;
	}

	const int32 CurFrameCount = GFrameCounter;
	for (UFXSystemComponent* Particle : allParticle)
	{
		if (IsValid(Particle))
		{
			if (PendingDeleteParticleList.Contains(Particle))
			{
				const FNeonShootWeaponPendingDeleteParticleInfo ParticleInfo = PendingDeleteParticleList[Particle];
				if (CurFrameCount >= ParticleInfo.AddFrameCount)
				{
					float delayTime = 0.f;
					if (!ParticleInfo.bHit)
					{
						delayTime = ParticleInfo.OwnerWeaponDataAsset.IsValid()
							            ? ParticleInfo.OwnerWeaponDataAsset->BulletTailFxDelayDeactiveTime
							            : 0.f;
					}
					UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(Particle, delayTime);
					PendingDeleteParticleList.Remove(Particle);
				}
			}
		}
	}
}

void UNeonBulletManager::ApplyWeaponDamageToLocalActor_Implementation(AActor* TargetActor,
                                                                      UNeonShootWeaponInstance* Weapon,
                                                                      UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
                                                                      const FHitResult& HitResult,
                                                                      float DamageMultiplier,
                                                                      bool bIsDamageMulti,
                                                                      FVector CauseOrgin,
                                                                      float DamageMultiRadius)
{
	if (!IsValid(TargetActor) || !Weapon || !ShootWeaponDataAsset)
	{
		return;
	}

	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(TargetActor))
	{
		FNeonDamageContext DamageContext;
		DamageContext.DamageCausersAddtional = Weapon;
		DamageContext.Instigator = Weapon->GetPawn();
		DamageContext.DamageCauser = Weapon->GetPawn();
		DamageContext.Damage = Weapon->GetDamage() * DamageMultiplier;
		DamageContext.DamageTypeTag = ShootWeaponDataAsset->DamageTypeTag;
		DamageContext.CommonDamageInfo = Weapon->GetCommonDamageConfig();
		DamageContext.DamageHitResult = HitResult;

		if (bIsDamageMulti)
		{
			DamageContext.DamageTypeTag = ShootWeaponDataAsset->DamageMultiTypeTag;
			DamageContext.DamageCauserExtendInfo.CauserOrigin = CauseOrgin;
			DamageContext.DamageCauserExtendInfo.DamageRadius = DamageMultiRadius;
		}
		
		UNeonHitCommon::ApplyDamage(TargetActor, DamageContext);
	}
}
