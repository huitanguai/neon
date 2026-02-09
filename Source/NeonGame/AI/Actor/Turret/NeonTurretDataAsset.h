#pragma once
#include "AI/NeonAICommon.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Component/NeonAIWeaponStateComponent.h"
#include "Engine/DataAsset.h"
#include "Equipment/NeonExplosionSystemStatics.h"

#include "NeonTurretDataAsset.generated.h"

enum class ECalculateProjectileMode : uint8;
class ULyraInventoryItemDefinition;
UENUM(BlueprintType)
enum class ETurretRotateMode : uint8
{
	Lerp = 0,      // 使用线性插值（渐进式减速）
	ConstantSpeed = 1  // 匀速旋转
};

UENUM(BlueprintType)
enum class EShootWeaponType : uint8
{
	Rifle = 0,//机枪
	Projectile = 1,//抛体
};

/**
 * 炮台数据配置
 */
UCLASS(Const)
class NEONGAME_API UNeonTurretDataAsset : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()
public:

	virtual void ApplyConfig(AActor* InActor) override;

	//仅配置武器为射出抛体时有效
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Turret ")
	ETurretRotateMode TurretRotateMode = ETurretRotateMode::Lerp;

	//被枪击中后是否播放击中UI表现
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Turret")
	bool bCanWeaponBroadcastHitNotify = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	float RotateLerpRate = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	float ConstantSpeedPerSecond  = 30.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	FName WeaponSocketName = "Weapon";
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	FName PitchBoneName = "pitch";

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	FVector ShootOffset2BasePose = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Destroyed")
	TObjectPtr<UFXSystemAsset> NeonTurretDestroyedFX;

	//炮台销毁特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Turret|Destroyed")
	float NeonTurretDestroyedFXLifeTime = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Destroyed")
	FVector NeonTurretDestroyedFXOffset = FVector::Zero();
	// //炮台持续时间，如果=0则永久存在。
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	// float TurretDuration = 0.f;
	

	//仰角最小值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	float PitchMinAngle = -90.f;

	//仰角最大值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	float PitchMaxAngle = 90.f;
	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Anim")
	TObjectPtr<UAnimSequence> PitchSequence;

	

	
	
	//目前只能装一把武器
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Turret")
	TArray<TSubclassOf<ULyraInventoryItemDefinition>> EquipmentItemIDs;

	//关于计算是否能射中、偏移多少
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Turret")
	FNeonAIFireConfig DefaultFireConfig;
	
	//仅配置武器为射出抛体时有效
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Turret ")
	ECalculateProjectileMode CalculateProjectileMode = ECalculateProjectileMode::FixedInitialSpeedLowAngle;

	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	bool bIsDelayFireOrStockpile = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsDelayFireOrStockpile", EditConditionHides))
	float DelayFireOrStockpileTime = 1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	bool bIsStockpile = false;

	
	//蓄力时间，会动态调整蓄力动画长度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileTime = 1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	TObjectPtr<UAnimMontage> StockpileMontage;


	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	TObjectPtr<UFXSystemAsset> NeonFireTurretBodyFX;
	
	//炮台特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Shoot")
	float NeonFireTurretBodyFXLifeTime = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	FVector NeonFireTurretBodyFXOffset = FVector::Zero();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	FRotator NeonFireTurretBodyFXRotator = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	TObjectPtr<UFXSystemAsset> NeonFireTurretBaseFX;
	
	//炮台特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Shoot")
	float NeonFireTurretBaseFXLifeTime = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	FVector NeonFireTurretBaseFXOffset = FVector::Zero();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	FRotator NeonFireTurretBaseFXRotator = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	TObjectPtr<UAnimMontage> FireMontage;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	TObjectPtr<UAnimMontage> ReloadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	FVector NeonAimingStartOffset = FVector::Zero();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	float MaxShootDistance = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	float MinShootDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	float MinChangeTargetTime = 1.f;

	//面向和目标角度差大于该值后开始射击
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	float ShootAngleThresholdDeg = 5.f;

	//炮台开火时周围玩家是否触发相机震动
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	bool bIsCameraShakeWhenFire = false;

	// 开火相机震动
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsCameraShakeWhenFire", EditConditionHides))
	TSubclassOf<UCameraShakeBase> TurretFireCameraShake = nullptr;
	// 开火相机震动scale
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsCameraShakeWhenFire", EditConditionHides))
	float TurretFireCameraShakeScale = 1.f;

	//触发相机震动的最远距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsCameraShakeWhenFire", EditConditionHides))
	float TurretFireCameraShakeMaxDistance = 1000.f;

	//炮台开火时是否发生爆炸效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot")
	bool bIsExplodeWhenFire = false;

	// 开火相机震动
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret|Shoot",meta = (EditCondition = "bIsExplodeWhenFire", EditConditionHides))
	FNeonExplosionParams TurretFireExplosionParams = FNeonExplosionParams();

	

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	// bool bDestroyWhenAmmoEmpty = false;

	//配置属性end

};