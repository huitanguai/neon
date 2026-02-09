// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileFragment_UltBeacon.h"
#include "DataRegistrySubsystem.h"
#include "AbilitySystem/Abilities/Ultimate/NeonBeaconData.h"
#include "AbilitySystem/Abilities/Ultimate/NeonSkillWarningSign.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "Character/LyraCharacter.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "Messages/NeonGameplayMessageStructType.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

void UProjectileFragment_UltBeacon::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	// 通知其他模块投掷信标已发射, 用于播放车型动画等逻辑
	if (AActor* OwnerPawn = Projectile->Owner)
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(OwnerPawn))
		{
			if (ALyraPlayerState* LyraPS = LyraCharacter->GetLyraPlayerState())
			{
				if (UGameplayMessageSubsystem::HasInstance(OwnerPawn))
				{
					FNeonThrowUltBeaconMessage VerbMessage;
					VerbMessage.Instigator = OwnerPawn;
					VerbMessage.PlayerUID = LyraPS->GetPlayerUID();
					UGameplayMessageSubsystem::Get(OwnerPawn).BroadcastMessage(BeaconLaunchEventTag, VerbMessage);
				}
			}
		}
	}
}

void UProjectileFragment_UltBeacon::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	AActor* OwnerPawn = Projectile->Owner;
	if (OwnerPawn && OwnerPawn->HasAuthority())
	{
		SpawnWarningSign(Projectile);
		SendEmitEvent(Projectile, Location);
	}
}

void UProjectileFragment_UltBeacon::SpawnWarningSign(ANeonProjectileBase* Projectile) const
{
	const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(BeaconRegistryId);
	if (IsValid(Projectile) && BeaconConfig && BeaconConfig->bShowWarningSign)
	{
		// 生成参数
		auto OwnerPawn = Cast<APawn>(Projectile->GetOwner());
		FVector Location = Projectile->GetActorLocation();
		FActorSpawnParameters SpawnParams;
		SpawnParams.Instigator = OwnerPawn;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		FTransform SpawnTransform(Location);

		TObjectPtr<AActor> InstPtr = Projectile->GetWorld()->SpawnActor<AActor>(WarningSignClass, SpawnTransform, SpawnParams);
		auto WarningSignInst = Cast<ANeonSkillWarningSign>(InstPtr);
		if (IsValid(WarningSignInst))
		{
			WarningSignInst->SetOwner(OwnerPawn);
			WarningSignInst->SetCountDownDuration(BeaconConfig->CountDownDuration);
			WarningSignInst->InitSignInfo(*BeaconConfig, Location);
		}
	}
}

void UProjectileFragment_UltBeacon::SendEmitEvent(ANeonProjectileBase* Projectile, FVector Location) const
{
	// 触发后续发射逻辑
	if (!UGameplayMessageSubsystem::HasInstance(Projectile)) return;

	if (AActor* OwnerPawn = Projectile->Owner)
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(OwnerPawn))
		{
			int64 PlayerUID = 0;
			if (LyraCharacter->GetLyraPlayerState())
			{
				PlayerUID = LyraCharacter->GetLyraPlayerState()->GetPlayerUID();
			}

			const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(BeaconRegistryId);
			FDataRegistryId UltimateSkillID = BeaconConfig->UltimateSkillID;
			if (UltimateSkillID.IsValid())
			{
				if (ANeonTrainBase* TrainBase = UNeonBlueprintFunctionLibrary::GetTrainActor(OwnerPawn))
				{
					TrainBase->ConfirmLaunchActive(PlayerUID, BeaconConfig->UltimateSkillID, TArray{Location});
				}
			}
		}
	}
}
