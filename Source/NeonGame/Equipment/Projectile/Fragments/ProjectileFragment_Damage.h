#pragma once

#include "CoreMinimal.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "ProjectileFragment.h"
#include "GameplayEffect.h"
#include "Character/NeonCharacterDefines.h"
#include "Equipment/NeonExplosionSystemStatics.h"
#include "ProjectileFragment_Damage.generated.h"

class UCurveFloat;
struct FProjectileData;
struct FProjectileHitInfoData;
struct FProjectileExplosionInfoData;
class ALyraPlayerState;
struct FSurfaceImpactEffect;

USTRUCT(BlueprintType)
struct FNeoHitParams
{
	GENERATED_BODY()

	FNeoHitParams()
	{
		DamageObjectTypeQueries.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitDamage")
	FGameplayTag HitDamageTypeTag;

	// HitBaseDamage
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitDamage", meta = (ClampMin = "0.0"))
	float HitBaseDamage = 100.0f;

	//HitCommonDamageConfig
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitDamage")
	FNeonCommonDamageConfig HitCommonDamageConfig;
	
	//检测的对象类型查询
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "HitDamage")
	TArray<TEnumAsByte<EObjectTypeQuery>> DamageObjectTypeQueries;
};

UENUM(meta = (Bitflags))
enum class EProjectileDamageType : uint8
{
	None      UMETA(DisplayName="None"),
	Explosion UMETA(DisplayName="Explosion"),
	Hit       UMETA(DisplayName="Hit"),
};
ENUM_CLASS_FLAGS(EProjectileDamageType)

/**
 * 投掷物伤害Fragment
 * 处理投掷物爆炸造成的伤害
 */
UCLASS(Blueprintable)
class NEONGAME_API UProjectileFragment_Damage : public UProjectileFragment
{
	GENERATED_BODY()

	UProjectileFragment_Damage()
	{
		bHasExplosion = false;
		bHasHit = false;
		ProjectileDamageType = 1 << static_cast<uint8>(EProjectileDamageType::Explosion);
	}
public:
	//默认 Explosion
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.EProjectileDamageType"))
	int32 ProjectileDamageType;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "bHasExplosion"))
	FNeonExplosionParams ExplosionParams;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "bHasHit"))
	FNeoHitParams HitParams;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="HitVFX",meta = (RowType = "/Script/NeonGame.FSurfaceImpactEffect"))
	TObjectPtr<UDataTable> SurfaceImpactEffectTable = nullptr;
	
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

	bool ConsumeWeaponShootAndStockpile(ANeonProjectileBase* Projectile) const;

	FProjectileHitInfoData ConvertHitResultToData(const FHitResult& HitResult, const ANeonProjectileBase* Projectile) const;

	void ApplyDamageFromHitInfo(const FProjectileHitInfoData& HitInfo, ANeonProjectileBase* Projectile) const;

	void ApplyDamageFromExplosionInfo(const FProjectileExplosionInfoData& ExplosionInfo, ANeonProjectileBase* Projectile) const;

	bool ShouldHandleProjectileOnAuthority(const ANeonProjectileBase* Projectile) const;

	ALyraPlayerState* GetPlayerState(const ANeonProjectileBase* Projectile) const;

	float GetGlobalDamageRate(const ANeonProjectileBase* Projectile) const;

	bool GetHasHit() const;
protected:
	void HandleServerTarget(ANeonProjectileBase* Projectile, AActor* Target, TArray<AActor*> IgnoreActors) const;
	
	void HandleClientTarget(ANeonProjectileBase* Projectile, AActor* Target) const;

	void PrintTargetNames(ENetMode NetMode, const TArray<AActor*>& PotentialTargets) const;

	virtual void PostLoad() override;

	virtual void PostInitProperties() override;
private:
	UPROPERTY(VisibleAnywhere, Transient)
	bool bHasExplosion;
	
	UPROPERTY(VisibleAnywhere, Transient)
	bool bHasHit;
	
#if WITH_EDITOR
	/** 从 ProjectileDamageType 计算两个 bool 的公共函数 */
	void UpdateConditionFlags()
	{
		bHasExplosion = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Explosion))) != 0;
		bHasHit       = (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Hit))) != 0;
	}
	
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override
	{
		Super::PostEditChangeProperty(PropertyChangedEvent);
		
		UpdateConditionFlags();

		UE_LOG(LogTemp, Log, TEXT("=== PostEditChangeProperty ==="));
		UE_LOG(LogTemp, Log, TEXT("ProjectileDamageType=%d, bHasExplosion=%d, bHasHit=%d"),ProjectileDamageType, bHasExplosion, bHasHit);

		if (GEditor)
		{
			GEditor->RedrawAllViewports();
		}
	}

	virtual bool CanEditChange(const FProperty* InProperty) const override
	{
		if (!Super::CanEditChange(InProperty))
			return false;

		const FName PropertyName = InProperty->GetFName();

		if (PropertyName == GET_MEMBER_NAME_CHECKED(UProjectileFragment_Damage, ExplosionParams))
		{
			return (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Explosion))) != 0;
		}

		if (PropertyName == GET_MEMBER_NAME_CHECKED(UProjectileFragment_Damage, HitParams))
		{
			return (ProjectileDamageType & (1 << static_cast<uint8>(EProjectileDamageType::Hit))) != 0;
		}

		return true;
	}
#endif

};