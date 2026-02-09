#include "ProjectileFragment_Trail.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "AkGameplayStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AkAudioEvent.h"

void UProjectileFragment_Trail::OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity,
                                                     float CustomExplodeDelay) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	// 添加轨迹特效
	if (!TrailEffect.IsNull())
	{
		if (Projectile->GetRootComponent())
		{
			FFXSystemSpawnParameters SpawnParams;
			SpawnParams.SystemTemplate = TrailEffect.LoadSynchronous();
			SpawnParams.AttachToComponent = Projectile->GetRootComponent();
			SpawnParams.Location = TrailLocationOffset;
			SpawnParams.Rotation = FRotator::ZeroRotator;
			SpawnParams.Scale = TrailScale;
			SpawnParams.LocationType = EAttachLocation::SnapToTarget;
			SpawnParams.bAutoDestroy = false;
			SpawnParams.bAutoActivate = true;
			SpawnParams.WorldContextObject = Projectile;

			UNiagaraComponent* TrailComponent = UNiagaraFunctionLibrary::SpawnSystemAttachedWithParams(SpawnParams);
			if (TrailComponent)
			{
				TrailComponent->Activate(true);
				// 存储引用以便后续使用
				Projectile->SetNiagaraTrailComponent(TrailComponent);
				TrailComponent->SetTickBehavior(ENiagaraTickBehavior::ForceTickFirst);
			}
		}
	}

	// 播放飞行音效
	if (!WhizzSound.IsNull())
	{
		int32 SoundID = UAkGameplayStatics::PostEvent(
			WhizzSound.LoadSynchronous(),
			Projectile,
			0,
			FOnAkPostEventCallback(),
			true
		);

		// 存储声音ID以便后续停止
		Projectile->SetWhizzSoundID(SoundID);
	}
}

void UProjectileFragment_Trail::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                     const FRotator& Rotation, EGrenadeDetonationType DetonationType,
                                                     const FHitResult& HitResult) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	// 设置轨迹淡出
	UNiagaraComponent* TrailComponent = Projectile->GetNiagaraTrailComponent();

	// 弱对象引用,DS上不会创建Niagara，这里不能判断Niagara，否则不会回池
	TWeakObjectPtr<UNiagaraComponent> WeakComp = TrailComponent;
	TWeakObjectPtr<ANeonProjectileBase> WeakGrenade = Projectile;

	FTimerHandle TrailTimerHandle;
	Projectile->GetWorld()->GetTimerManager().SetTimer(TrailTimerHandle, [WeakComp, WeakGrenade]()
	{
		if (WeakComp.IsValid())
		{
			WeakComp->Deactivate();
			WeakComp->SetAutoDestroy(true);
		}

		if (WeakGrenade.IsValid())
		{
			// 在轨迹淡出后设置投掷物为非活动状态
			WeakGrenade->RecycleProjectile();
		}
	}, TrailFadeTime, false);


	// 停止飞行音效
	int32 SoundID = Projectile->GetWhizzSoundID();
	if (SoundID != 0)
	{
		UNeonBlueprintFunctionLibrary::StopSoundEvent(SoundID);
		Projectile->SetWhizzSoundID(0);
	}
}

void UProjectileFragment_Trail::StopTrailAndSound(ANeonProjectileBase* Grenade) const
{
	if (!IsValid(Grenade) || !Grenade->GetWorld())
	{
		return;
	}
	
	if (UNiagaraComponent* TrailComp = Grenade->GetNiagaraTrailComponent())
	{
		TrailComp->Deactivate();
		TrailComp->SetAutoDestroy(true);
		Grenade->SetNiagaraTrailComponent(nullptr);
	}

	if (int32 WhizzID = Grenade->GetWhizzSoundID())
	{
		UNeonBlueprintFunctionLibrary::StopSoundEvent(WhizzID);
		Grenade->SetWhizzSoundID(0);
	}
}
