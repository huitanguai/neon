#include "ProjectileFragment_Damage.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Physics/LyraCollisionChannels.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/Projectile/Subsystem/NeonProjectileSubsystem.h"
#include "Weapons/NeonBulletManager.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Base/Hit/NeonDismemberPart.h"
#include "Player/LyraPlayerState.h"
#include "NeonGame/Destroyable/SceneDestroyable.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Base/Teams/NeonTeamAgentBase.h"
#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Equipment/NeonExplosionSystemStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonRocketWeaponInstance.h"
#include "Equipment/Projectile/Data/ProjectileHitInfoData.h"
#include "Weapons/NeonWeaponDefine.h"
#include "Tools/NeonLogSetting.h"

#define IS_STANDALONE_OR_DEDICATED(NetMode) ((NetMode) <= NM_DedicatedServer)

void UProjectileFragment_Damage::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
    Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
    if (!Projectile) return;
    bool bExplosion = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Explosion))) != 0;
    ENetMode NetMode = Projectile->GetNetMode();
    // ENetRole NetRole = Projectile->GetLocalRole();
    // NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::OnProjectileExploded ProjectileDamageType %d bHasExplosion %d NetMode %d NetRole %d HasAuthority %d"),ProjectileDamageType,bExplosion,NetMode,NetRole, Projectile->HasAuthority());
    if (!bExplosion) return;
    
    TArray<AActor*> PotentialTargets;
    UNeonExplosionSystemStatics::GetTargetsInExplosionRange(Projectile, Location, ExplosionParams, PotentialTargets,TArray<AActor*>());
    if (PotentialTargets.IsEmpty()) return;

    // PrintTargetNames(NetMode,PotentialTargets);
    bool bShouldHandleProjectile = ShouldHandleProjectileOnAuthority(Projectile);
    if (NetMode == NM_Client && bShouldHandleProjectile)
    {
        FProjectileExplosionInfoData ExplosionInfo;
        ExplosionInfo.ProjectileID = Projectile->GetProjectileGuid();
        ExplosionInfo.ExplosionLocation = Location;
        ExplosionInfo.ExplosionRotation = Rotation;
        ExplosionInfo.Timestamp = Projectile->GetWorld()->GetTimeSeconds();
        float DamageRate = GetGlobalDamageRate(Projectile);
        TArray<AActor*> IgnoreActors(PotentialTargets);
        for (AActor* Target : PotentialTargets)
        {
            if (!IsValid(Target)) continue;
            
            FProjectileExplosionTargetInfoData TargetInfo;
            TargetInfo.TargetActor = Target;
            TargetInfo.TargetLocation = Target->GetActorLocation();
            TargetInfo.DistanceFromCenter = FVector::Distance(Location, TargetInfo.TargetLocation);
            bool bIsClientOnlyTarget = false;
            if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Target))
            {
                bIsClientOnlyTarget = DamageableTarget->IsClientOnlyTarget();
            }
            if (bIsClientOnlyTarget)
            {
                HandleClientTarget(Projectile, Target);
            }
            else
            {
                bool bAdd = false;
                if (Target->IsA<ASceneDestroyable>())
                {
                    TargetInfo.ExplosionType = EProjectileExplosionType::SceneDestroyable;
                    bAdd = true;
                }
                else
                {
                    FHitResult OutHitResult;
                    bool bHasLineOfSight = UNeonExplosionSystemStatics::CheckLineOfSight(Projectile, Location, Target, ExplosionParams, OutHitResult, IgnoreActors, true);
                    bAdd = bHasLineOfSight;
                    if (!bHasLineOfSight)
                    {
                        TArray<FVector> ExtraPoints = UNeonExplosionSystemStatics::GetTargetAdditionalHitPoints(Projectile, Target);
                        if (bool bHasHitPoints = UNeonExplosionSystemStatics::CheckAdditionalHitPoints(Projectile, Projectile->GetActorLocation(), ExtraPoints, IgnoreActors, Target, OutHitResult, true))
                        {
                            TargetInfo.ExplosionType = EProjectileExplosionType::AdditionalHitPoints;
                            bAdd = true;
                        }
                    }
                    TargetInfo.DistanceFromCenter = OutHitResult.Distance;
                    TargetInfo.Component = OutHitResult.GetComponent();
                    TargetInfo.BoneName = OutHitResult.BoneName;
                    TargetInfo.HitItem = OutHitResult.Item;
                    TargetInfo.Location = OutHitResult.ImpactPoint;
                    TargetInfo.Normal = OutHitResult.ImpactNormal;
                    TargetInfo.HitPhysicalSurface = OutHitResult.PhysMaterial.IsValid() ?UPhysicalMaterial::DetermineSurfaceType(OutHitResult.PhysMaterial.Get()): EPhysicalSurface::SurfaceType_Default;
                }
                if (!bAdd) continue;

                if (TargetInfo.DistanceFromCenter <= ExplosionParams.ImpulseRadius)
                {
                    float Ratio = UNeonExplosionSystemStatics::CalculateRatio(TargetInfo.DistanceFromCenter, ExplosionParams);
                    Ratio *= DamageRate;
                    TargetInfo.ExplosionRatio = Ratio;
                    ExplosionInfo.Targets.Add(TargetInfo);
                }
            }
        }
        if (!ExplosionInfo.Targets.IsEmpty())
        {
            if (ALyraPlayerState* PlayerState = GetPlayerState(Projectile))
            {
                PlayerState->ServerProcessExplosionInfo(ExplosionInfo);
            }
        }
        return;
    }
    
    if (IS_STANDALONE_OR_DEDICATED(NetMode))
    {
        if (NetMode == NM_DedicatedServer && bShouldHandleProjectile)
        {
            // Wait for client to send explosion info  ApplyDamageFromExplosionInfo
            return;
        }

        if (!ConsumeWeaponShootAndStockpile(Projectile))
        {
            return;
        }
        
        TArray<AActor*> IgnoreActors(PotentialTargets);
        for (AActor* Target : PotentialTargets)
        {
            HandleServerTarget(Projectile, Target, IgnoreActors);
        }
    }
    else
    {
        // 客户端简化处理 获取爆炸范围内的所有Actor
        for (AActor* Target : PotentialTargets)
        {
            HandleClientTarget(Projectile, Target);
        }
    }
}

bool UProjectileFragment_Damage::ConsumeWeaponShootAndStockpile(ANeonProjectileBase* Projectile) const
{
    // 武器发射的需要额外校验子弹数量; 蓄力炮校验蓄力值是否达标
    if (Projectile && Projectile->WeaponInstance.IsValid())
    {
        if (UNeonBulletManager* Manager = UNeonBulletManager::Get(Projectile))
        {
            if (ALyraCharacter* Character = Cast<ALyraCharacter>(Projectile->GetOwner()))
            {
                // 子弹校验
                if (!Manager->UseServerCacheBulletNum(Character, Projectile->WeaponInstance.Get(), 1))
                {
                    NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::ConsumeWeaponShootAndStockpile UseServerCacheBulletNum return"));
                    return false;
                }
                //蓄力炮校验
                if (UNeonRocketWeaponInstance* RocketWeaponInstance = Cast<UNeonRocketWeaponInstance>(Projectile->WeaponInstance.Get()))
                {
                    if (!RocketWeaponInstance->ServerCheckStockpileIsCanShoot(Projectile->GetProjectileShootID()))
                    {
                        NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::ConsumeWeaponShootAndStockpile ServerCheckStockpileIsCanShoot return"));
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

FProjectileHitInfoData UProjectileFragment_Damage::ConvertHitResultToData(const FHitResult& HitResult, const ANeonProjectileBase* Projectile) const
{
    FProjectileHitInfoData HitInfo;
    HitInfo.bIsHit = HitResult.bBlockingHit;
    HitInfo.Actor = HitResult.GetActor();
    HitInfo.Component = HitResult.GetComponent();
    HitInfo.BoneName = HitResult.BoneName;
    HitInfo.Location = HitResult.ImpactPoint;
    HitInfo.Normal = HitResult.ImpactNormal;
    HitInfo.HitItem = HitResult.Item;
    HitInfo.Timestamp = Projectile->GetWorld()->GetTimeSeconds();
    HitInfo.ProjectileLocation = Projectile->GetActorLocation();
    HitInfo.ProjectileID = Projectile->GetProjectileGuid();
    HitInfo.HitPhysicalSurface = HitResult.PhysMaterial.IsValid() ?UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get()): EPhysicalSurface::SurfaceType_Default;
    return HitInfo;
}

void UProjectileFragment_Damage::ApplyDamageFromHitInfo(const FProjectileHitInfoData& HitInfo, ANeonProjectileBase* Projectile) const
{
    AActor* Actor = HitInfo.Actor.Get();
    if (!Actor) return;
    if (!Projectile) return;

    bool bExplosion = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Explosion))) != 0;
    if (!bExplosion)
    {
        if (!ConsumeWeaponShootAndStockpile(Projectile))
        {
            return;
        }
    }
    
    FHitResult HitResult(Actor,HitInfo.Component.Get(),HitInfo.Location,HitInfo.Normal);
    HitResult.bBlockingHit = HitInfo.bIsHit;
    HitResult.BoneName = HitInfo.BoneName;
    HitResult.ImpactNormal = HitInfo.Normal;
    HitResult.TraceStart = HitInfo.ProjectileLocation;
    HitResult.TraceEnd = HitInfo.Location;
    HitResult.Distance = FVector::Distance(HitInfo.ProjectileLocation, HitInfo.Location);

    float DamageRate = GetGlobalDamageRate(Projectile);
    FNeonDamageContext DamageContext;
    DamageContext.Instigator = Projectile->GetOwner();
    DamageContext.DamageCauser = Projectile;
    DamageContext.DamageHitResult = HitResult;
    DamageContext.Damage = HitParams.HitBaseDamage * DamageRate;
    DamageContext.CommonDamageInfo = HitParams.HitCommonDamageConfig;
    DamageContext.DamageCauserExtendInfo.CauserOrigin = HitResult.TraceStart;
    DamageContext.DamageTypeTag = HitParams.HitDamageTypeTag;
    
    if (Projectile->WeaponInstance.Get())
    {
        // 子弹等级加成
        float BulletLevelDamageMultiplier = 1.f;
        int32 AttackLevelAdd = 0;
        UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(Projectile, Projectile->WeaponInstance->GetCurrentMagazineItemID(), BulletLevelDamageMultiplier, AttackLevelAdd);
        DamageContext.Damage *= BulletLevelDamageMultiplier;
        DamageContext.CommonDamageInfo.AttackLevel += AttackLevelAdd;
    }
    
    UNeonHitCommon::ApplyDamage(Actor, DamageContext);
    ENetMode NetMode = Projectile->GetNetMode(); 
    ENetRole NetRole = Projectile->GetLocalRole();
    FString InstigatorName = Projectile->GetOwner()?Projectile->GetOwner()->GetName():"No Instigator";
    NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::ApplyDamageFromHitInfo NetMode %d NetRole %d Actor %s Instigator %s"), NetMode, NetRole, *Actor->GetName(),*InstigatorName);
}

void UProjectileFragment_Damage::ApplyDamageFromExplosionInfo(const FProjectileExplosionInfoData& ExplosionInfo,ANeonProjectileBase* Projectile) const
{
    if (!Projectile) return;

     if (!ConsumeWeaponShootAndStockpile(Projectile))
    {
        return;
    }
    
    ENetMode NetMode = Projectile->GetNetMode(); 
    ENetRole NetRole = Projectile->GetLocalRole();
    if (!IS_STANDALONE_OR_DEDICATED(NetMode))
    {
        NEON_UE_LOG(this, LogNeonProjectile, Warning, TEXT("UProjectileFragment_Damage::ApplyDamageFromExplosionInfo called on non-authority"));
        return;
    }
    FString InstigatorName = Projectile->GetOwner()?Projectile->GetOwner()->GetName():"No Instigator";
    NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::ApplyDamageFromExplosionInfo NetMode %d NetRole %d Instigator %s"), NetMode, NetRole, *InstigatorName);
    for (const FProjectileExplosionTargetInfoData& TargetInfo : ExplosionInfo.Targets)
    {
        AActor* Target = TargetInfo.TargetActor.Get();
        if (!IsValid(Target)) continue;
        float FinalRatio = TargetInfo.ExplosionRatio;
        // FinalRatio = FMath::Clamp(FinalRatio, 0.f, 1.f);
        FHitResult Hit;
        Hit.bBlockingHit = true;
        Hit.TraceStart = ExplosionInfo.ExplosionLocation;
        Hit.TraceEnd   = TargetInfo.TargetLocation;
        Hit.Location   = TargetInfo.Location;
        Hit.Distance   = TargetInfo.DistanceFromCenter;
        float ImpulseVelocity = 0;
        if (TargetInfo.ExplosionType == EProjectileExplosionType::LineOfSight)
        {
            ImpulseVelocity = ExplosionParams.ImpulseVelocity;
        }
        UNeonExplosionSystemStatics::ApplyExplosionDamageAndImpact(Projectile->GetOwner(), Projectile, Target, Hit, ExplosionParams, FinalRatio, ImpulseVelocity);
    }
}

bool UProjectileFragment_Damage::ShouldHandleProjectileOnAuthority(const ANeonProjectileBase* Projectile) const
{
    if (!Projectile) return false;
    ENetMode NetMode = Projectile->GetNetMode();
    ENetRole NetRole = Projectile->GetLocalRole();
    if (ALyraPlayerState* PlayerState = GetPlayerState(Projectile))
    {
        if ((NetMode == NM_Client || NetMode == NM_DedicatedServer) && NetRole == ROLE_Authority)
        {
            return true;
        }
    }
    return false;
}

ALyraPlayerState* UProjectileFragment_Damage::GetPlayerState(const ANeonProjectileBase* Projectile) const
{
    if (IsValid(Projectile))
    {
        if (ALyraCharacter* Instigator = Cast<ALyraCharacter>(Projectile->GetOwner()))
        {
            return Cast<ALyraPlayerState>(Instigator->GetPlayerState());
        }
    }

    return nullptr;
}

float UProjectileFragment_Damage::GetGlobalDamageRate(const ANeonProjectileBase* Projectile) const
{
    if (!Projectile) return 1.f;
    if (Projectile->GetProjectileData().IsProjectileFromCharacter())
    {
        if (ALyraPlayerState* PlayerState = GetPlayerState(Projectile))
        {
            return PlayerState->GetShootWeaponDamageRate();
        }
    }
    return 1.f;
}

bool UProjectileFragment_Damage::GetHasHit() const
{
    bool bHit = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Hit))) != 0;
    return bHit;
}

void UProjectileFragment_Damage::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
    Super::OnProjectileBounce(Projectile, HitResult);
    if (!Projectile) return;

    ENetMode NetMode = Projectile->GetNetMode();
    ENetRole NetRole = Projectile->GetLocalRole();
    bool bHit = GetHasHit();
    FString Name = bHit ? HitResult.GetActor()->GetName():"not hit";
    FString WeaponInstanceName = Projectile->WeaponInstance.Get() ? Projectile->WeaponInstance.Get()->GetName():"not WeaponInstance";
    bool bShouldHandleProjectile = ShouldHandleProjectileOnAuthority(Projectile);
    NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::OnProjectileHit ProjectileDamageType %d IS_STANDALONE_OR_DEDICATED %d bHit %d name %s bShouldHandleProjectile %d WeaponInstance %p WeaponInstanceName %s"),
        ProjectileDamageType,IS_STANDALONE_OR_DEDICATED(NetMode),bHit,*Name,bShouldHandleProjectile,Projectile->WeaponInstance.Get(),*WeaponInstanceName);
    if (!bHit) return;

    if (NetMode == NM_Client && bShouldHandleProjectile) //CLIENT: Send hit info to server
    {
        if (ALyraPlayerState* PlayerState = GetPlayerState(Projectile))
        {
            FProjectileHitInfoData HitInfo = ConvertHitResultToData(HitResult, Projectile);
            PlayerState->SendHitInfoToServer(HitInfo);
        }
        return;
    }
    
    if (IS_STANDALONE_OR_DEDICATED(NetMode))
    {
        if (NetMode == NM_DedicatedServer && bShouldHandleProjectile)
        {
            return; // Wait for client to send hit info  ApplyDamageFromHitInfo
        }
        
        bool bExplosion = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Explosion))) != 0;
        if (!bExplosion)
        {
            if (!ConsumeWeaponShootAndStockpile(Projectile))
            {
                return;
            }
        }

        float DamageRate = GetGlobalDamageRate(Projectile);
        FNeonDamageContext DamageContext;
        DamageContext.Instigator = Projectile->GetOwner();
        DamageContext.DamageCauser = Projectile;
        DamageContext.DamageHitResult = HitResult;
        DamageContext.Damage = HitParams.HitBaseDamage * DamageRate;
        DamageContext.CommonDamageInfo = HitParams.HitCommonDamageConfig;
        DamageContext.DamageCauserExtendInfo.CauserOrigin = HitResult.TraceStart;
        DamageContext.DamageTypeTag = HitParams.HitDamageTypeTag;
        
        if (Projectile->WeaponInstance.Get())
        {
            // 子弹等级加成
            float BulletLevelDamageMultiplier = 1.f;
            int32 AttackLevelAdd = 0;
            UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(Projectile, Projectile->WeaponInstance->GetCurrentMagazineItemID(), BulletLevelDamageMultiplier, AttackLevelAdd);
            DamageContext.Damage *= BulletLevelDamageMultiplier;
            DamageContext.CommonDamageInfo.AttackLevel += AttackLevelAdd;
        }
        
        UNeonHitCommon::ApplyDamage(HitResult.GetActor(), DamageContext);
        NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::OnProjectileHit ProjectileDamageType %d IS_STANDALONE_OR_DEDICATED %d bHit %d name %s Damage %.2f"), ProjectileDamageType,IS_STANDALONE_OR_DEDICATED(NetMode),bHit,*Name,DamageContext.Damage);
    }
}

void UProjectileFragment_Damage::HandleServerTarget(ANeonProjectileBase* Projectile, AActor* Target, TArray<AActor*> IgnoreActors) const
{
    if (!IsValid(Target))  return;
    if (!IsValid(Projectile))  return;
    // NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::HandleServerTarget Projectile Target:%s"),*Target->GetName());   
    if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Target))
    {
        if (DamageableTarget->IsClientOnlyTarget())
        {
            // 跳过客户端伤害对象，直接在服务器端会判断不准
            return;
        }
    }

    float DamageRate = GetGlobalDamageRate(Projectile);
    FHitResult Hit;
    // 场景破坏物
    if (Target->IsA<ASceneDestroyable>())
    {
        float Ratio = UNeonExplosionSystemStatics::CalculateDamageRatio(Hit.Distance, ExplosionParams);
        Ratio *= DamageRate;
        UNeonExplosionSystemStatics::ApplyExplosionDamage(Projectile->GetOwner(), Projectile, Target,  Hit, ExplosionParams, Ratio);
        return;
    }
    
    // 先试主 LOS
    if (UNeonExplosionSystemStatics::CheckLineOfSight(Projectile, Projectile->GetActorLocation(), Target, ExplosionParams, Hit, IgnoreActors))
    {
        // NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::HandleServerTarget CheckLineOfSight Projectile %p Target %s"),Projectile,*Target->GetName());
        float Ratio = UNeonExplosionSystemStatics::CalculateDamageRatio(Hit.Distance, ExplosionParams);
        Ratio *= DamageRate;
        UNeonExplosionSystemStatics::ApplyExplosionDamageAndImpact(Projectile->GetOwner(), Projectile, Target, Hit, ExplosionParams, Ratio, ExplosionParams.ImpulseVelocity);
        return;
    }

    TArray<FVector> ExtraPoints = UNeonExplosionSystemStatics::GetTargetAdditionalHitPoints(Projectile, Target);
    if (UNeonExplosionSystemStatics::CheckAdditionalHitPoints(Projectile, Projectile->GetActorLocation(), ExtraPoints, IgnoreActors, Target, Hit))
    {
        // NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::HandleServerTarget CheckAdditionalHitPoints Projectile %p Target %s"),Projectile,*Target->GetName());
        float Ratio = UNeonExplosionSystemStatics::CalculateDamageRatio(Hit.Distance, ExplosionParams);
        Ratio *= DamageRate;
        UNeonExplosionSystemStatics::ApplyExplosionDamage(Projectile->GetOwner(), Projectile, Target, Hit, ExplosionParams, Ratio);
    }
}

void UProjectileFragment_Damage::HandleClientTarget(ANeonProjectileBase* Projectile, AActor* Target) const
{
    if (!IsValid(Target) || !IsValid(Projectile))
        return;
            
    if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Target))
    {
        // NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::HandleClientTarget Projectile %p Target %s  IsClientOnlyTarget %d"),Projectile,*Target->GetName(),DamageableTarget->IsClientOnlyTarget());
        if (DamageableTarget->IsClientOnlyTarget())
        {
            // 断肢、已经死亡的AI会走到这里，直接简化处理，不用射线检测
            FHitResult Hit;
            Hit.bBlockingHit = true;
            Hit.TraceStart = Projectile->GetActorLocation();
            Hit.TraceEnd = Target->GetActorLocation();
            Hit.Location = Target->GetActorLocation();
            Hit.Distance = FVector::Distance(Hit.TraceStart, Hit.TraceEnd);
            float Ratio = 1.0f; //UNeonExplosionSystemStatics::CalculateDamageRatio(Hit.Distance, ExplosionParams);
            UNeonExplosionSystemStatics::ApplyExplosionDamage(Projectile->GetOwner(), Projectile, Target, Hit, ExplosionParams, Ratio);
        }
    }
}

void UProjectileFragment_Damage::PrintTargetNames(ENetMode NetMode, const TArray<AActor*>& PotentialTargets) const
{
    TArray<FString> TargetNames;
    for (AActor* Target : PotentialTargets)
    {
        if (IsValid(Target))
        {
            TargetNames.Add(Target->GetName());
        }
    }
    FString AllNamesString = FString::Join(TargetNames, TEXT(", "));
    NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Damage::OnProjectileExploded IS_STANDALONE_OR_DEDICATED %d PotentialTargets %d TargetNames %s"),IS_STANDALONE_OR_DEDICATED(NetMode),PotentialTargets.Num(),*AllNamesString);
}

void UProjectileFragment_Damage::PostLoad()
{
    Super::PostLoad();
#if WITH_EDITOR
    UpdateConditionFlags();
#endif
}

void UProjectileFragment_Damage::PostInitProperties()
{
    Super::PostInitProperties();
#if WITH_EDITOR
    UpdateConditionFlags();
#endif
}
