// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/TargetData/GameplayAbilityTargetData_Preplace.h"
#include "Curves/CurveVector.h"
#include "UObject/Object.h"
#include "HAL/IConsoleManager.h"
#include "Particles/ParticleSystem.h"
#include "Engine/DataTable.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "NeonWeaponDefine.generated.h"

/**
 * 武器Define
 */

class UNiagaraSystem;
class UAkAudioEvent;
class UMaterialInterface;
enum EPhysicalSurface : int;
class UNeonShootWeaponInstance;
class UFXSystemComponent;
DECLARE_LOG_CATEGORY_EXTERN(ShootWeaponLog, Log, All);
extern TAutoConsoleVariable<int32> CVarWeaponFireLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponBallisticLogicLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponBulletLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponSingleContinueShootLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawShootLine;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletLine;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletEffectLine;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletPredictHit;
extern TAutoConsoleVariable<int32> CvarShootWeaponDebugLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponAnimationDebugLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponSoundDebugLog;
extern TAutoConsoleVariable<int32> CvarShootWeaponImpacEffectDebugLog;
extern TAutoConsoleVariable<int32> CvarGlobalShootWeaponUnlimitBullet;
extern TAutoConsoleVariable<int32> CvarGlobalShootWeaponUnlimitSpareBullet;
extern TAutoConsoleVariable<int32> CvarPlayHolsterAnim;
extern TAutoConsoleVariable<int32> CvarPlaySpawnEffect;
extern TAutoConsoleVariable<int32> CvarShootWepaonStcokpileDebugLog;
extern TAutoConsoleVariable<int32> CvarShootWepaonDrawPanelDebug;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletMultiDamageSphere;
extern TAutoConsoleVariable<int32> CvarAIShootWeaponDrawDebug;
extern TAutoConsoleVariable<int32> CvarShootWeaponDrawVirtualIKPointDebug;


USTRUCT(BlueprintType)
struct FNeonGameplayAbilityTargetData_GunFire : public FGameplayAbilityTargetData
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	int32 FireCount = 1;
	
	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(int32 InFireCount);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_GunFire::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_GunFire> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_GunFire>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};

// 武器弹道配置
USTRUCT(BlueprintType)
struct FWeaponTrajectoryConfig
{
	GENERATED_USTRUCT_BODY()

	int32 LoopOffsetIndex = 0;
	int32 MaxInitialShots = 0;
	TArray<FQuat> ProjectilePatterns;

	FWeaponTrajectoryConfig()
	{
		LoopOffsetIndex = 0;
		MaxInitialShots = 0;
		ProjectilePatterns.Empty();
	}
};

// 隐藏准心的source
UENUM(BlueprintType)
enum class EHiddenCrossHairSource : uint8
{
	WithOutAim  ,			
	ItemWheel   ,		
	Reload	    ,
	ThrowGrenade ,
};

// 反冲类型
UENUM(BlueprintType)
enum class ERecoilType : uint8
{
	None			,
	Soft			,
	Hard			
};

// 弹簧类型
UENUM(BlueprintType)
enum class ESpringType : uint8
{
	None			,
	Soft			,
	Hard			,
	Immediately		
};

// 影响弹道系数
USTRUCT(BlueprintType)
struct FRecoilFactor4D
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FFactor4D")
	FVector2D RecoilFactor = FVector2D::UnitVector;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FFactor4D")
	FVector2D RandomFactor = FVector2D::UnitVector;

	FRecoilFactor4D() {}
	FRecoilFactor4D(FVector2D x, FVector2D y)
	{
		RecoilFactor = x;
		RandomFactor = y;
	}
};

// 影响弹道系数
USTRUCT(BlueprintType)
struct FRecoilPoseFactor
{
	GENERATED_USTRUCT_BODY()
	
	// ADS系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BollisticPoseFactor")
	FRecoilFactor4D FactorAim;
	// 腰射系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BollisticPoseFactor")
	FRecoilFactor4D FactorNoAim;
};

USTRUCT(BlueprintType)
struct FNeonShootWeaponUploadSimulateBullet
{
	GENERATED_BODY()

	UPROPERTY()
	FVector ShootStart = FVector::ZeroVector;

	UPROPERTY()
	FVector ShootVelocity = FVector::ZeroVector;

	UPROPERTY()
	float HitDistance = 0;

	UPROPERTY()
	int32 ShootID = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 SegementShootCount = 0;

	UPROPERTY()
	TWeakObjectPtr<AActor> ShooterShowActor;
	
	UPROPERTY()
	FName TrackBoneName = NAME_None;
	
	UPROPERTY()
	TWeakObjectPtr<AActor> TrackActor = nullptr;

	// 是否是分裂的
	UPROPERTY(BlueprintReadWrite)
	bool bIsSplitBullet = false;
};

USTRUCT(Blueprintable, BlueprintType)
struct FWeaponHitInfoData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bIsHit = false;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<class AActor> Actor;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<class UPrimitiveComponent> Component;

	UPROPERTY(BlueprintReadWrite)
	FName BoneName;

	UPROPERTY(BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector Normal = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	int32 HitItem = 0;

	UPROPERTY(BlueprintReadWrite)
	TEnumAsByte<EPhysicalSurface> HitPhysicalSurface = EPhysicalSurface::SurfaceType1;
};

// 子弹碰撞触发类型
UENUM(BlueprintType)
enum class EBulletUploadHitType : uint8
{
	None				,
	Normal				,
	Block				,
	Jump				,
	Penetrate			,
};

USTRUCT(Blueprintable, BlueprintType)
struct FShootWeaponBulletUploadInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 ShootID = 0;

	UPROPERTY(BlueprintReadWrite)
	FVector StartPos = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector StartVel = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector FinalPos = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector JumpPos = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadWrite)
	float DamageAmount = 0.f;
	
	UPROPERTY(BlueprintReadWrite)
	FVector Vel = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	EBulletUploadHitType HitType = EBulletUploadHitType::None;

	//是否是分裂出来的子弹
	UPROPERTY(BlueprintReadWrite)
	bool bIsSplitBullet = false;

	UPROPERTY(BlueprintReadWrite)
	FWeaponHitInfoData HitInfoData;

	//如果子弹有范围伤害则有此数据
	UPROPERTY(BlueprintReadWrite)
	TArray<FWeaponHitInfoData> MultiHitInfoData;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<UNeonShootWeaponInstance> OwnWeaponInstance = nullptr;
	
	static FHitResult GenerateHitResultFromHitInfoData(const FWeaponHitInfoData& HitInfoData, const FVector& TraceStart)
	{
		FHitResult HitResult(
			HitInfoData.Actor.Get(),
			HitInfoData.Component.Get(),
			HitInfoData.Location,
			HitInfoData.Normal
		);

		HitResult.BoneName = HitInfoData.BoneName;
		HitResult.Item = HitInfoData.HitItem;
		HitResult.bBlockingHit = true;
		HitResult.TraceStart = TraceStart;
		HitResult.TraceEnd = HitInfoData.Location;
		HitResult.Distance = (TraceStart - HitInfoData.Location).Size();

		return HitResult;
	}
	
	static FWeaponHitInfoData MakeWeaponHitInfoDataFromHitResult(const FHitResult& HitResult)
	{
		FWeaponHitInfoData HitInfoData;
		HitInfoData.bIsHit = true;
		HitInfoData.Actor = HitResult.GetActor();
		HitInfoData.Component = HitResult.Component;
		HitInfoData.BoneName = HitResult.BoneName;
		HitInfoData.Location = HitResult.ImpactPoint;
		HitInfoData.Normal = HitResult.ImpactNormal;
		HitInfoData.HitItem = HitResult.Item;
		HitInfoData.HitPhysicalSurface = HitResult.PhysMaterial.IsValid() ?
			UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get())
			: EPhysicalSurface::SurfaceType_Default;

		return HitInfoData;
	}
};

// 武器开火检测起点
UENUM(BlueprintType)
enum class EFireTraceStartType : uint8
{
	CameraPos			,
	EyeHeight			,
	FirePos			
};

// 武器开火方向选择
UENUM(BlueprintType)
enum class EFireTraceDirType : uint8
{
	CameraDir			,
	FirSoceketDir		,
	Extensionline			
};

USTRUCT(BlueprintType)
struct FSurfaceImpactEffect : public FTableRowBase
{
	GENERATED_BODY()

	// 物理表面类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<EPhysicalSurface> SurfaceType;

	// 物理表面类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TypeName = TEXT("Default");

	// 中文描述
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName DescriptionName;

	// 弹孔贴花
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	TObjectPtr<UMaterialInterface> DecalMaterial;
	
	// 弹孔贴花大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	FVector DecalSize = FVector(1.0f, 1.0f, 1.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeScreenSize = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeStartDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeDuration = 0.01f;
	
	// 击中特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Effect")
	TArray<TObjectPtr<UNiagaraSystem>> ImpactEffects;

	// 飞扑落地特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive Effect")
	TArray<TObjectPtr<UNiagaraSystem>> Dive2FloorEffects;
};

USTRUCT(BlueprintType)
struct FNeonWeaponRandomRange
{
	GENERATED_BODY()

	// 下限值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float MinValue = 0.0f;

	// 上限值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float MaxValue = 1.0f;

	float GetRandomValue() const
	{
		return FMath::RandRange(MinValue, MaxValue);
	}
};


// 覆盖姿势
USTRUCT(BlueprintType)
struct FWeaponOverlayPoseData
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	float MotionWeight = 1.f;
				
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	float ConstraintWeight = 1.f;
			
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	float CopyBaseHandWeight = 1.f;
			
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	float CopyBaseLowerarmWeight = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	float CopyLeftHandWeight = 1.f;

	//用于过滤掉瞄准下呼吸动画的抖动，一般别开
	UPROPERTY(EditDefaultsOnly,BlueprintReadWrite,category = "Config")
	float OverlayLookAtWeight = 0.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	FRotator RotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	FVector TranslationOffset = FVector::ZeroVector;

	// 腰射状态下基于肩射的手部偏移值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	FVector HipTranslationOffset = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	FName BlendMaskName = "OverlayPose_Rlx";

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	TObjectPtr<class UBlendSpace> AimOffset = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	TObjectPtr<class UAnimSequence> OverlayPose = nullptr;
	
	//从base pose中提取的IK手部位置偏移
	UPROPERTY(BlueprintReadOnly, Category = "RunTime")
	FTransform Overlay_IK_Hand_L_Offset;

	//从base pose中提取的IK gun位置偏移
	UPROPERTY(BlueprintReadOnly, Category = "RunTime")
	FTransform Overlay_IK_Gun_Offset;

	UPROPERTY(BlueprintReadOnly, Category = "RunTime")
	FTransform IK_Hand_ROverlay2BaseOffset = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly,Category = "RunTime")
	float ItemRZ = 0.f;	
};

USTRUCT()
struct FLyraEquipmentActorToSpawn
{
	GENERATED_BODY()

	FLyraEquipmentActorToSpawn()
	{
	}

	UPROPERTY(EditAnywhere, Category=Equipment)
	TSubclassOf<AActor> ActorToSpawn;

	UPROPERTY(EditAnywhere, Category=Equipment)
	FName AttachSocket = FName("WeaponR_Socket");

	UPROPERTY(EditAnywhere, Category=Equipment)
	FTransform AttachTransform;

	UPROPERTY(EditAnywhere, Category=Equipment)
	bool bSpawnBackAttachActor = false;

	UPROPERTY(EditAnywhere, Category=Equipment, meta = (EditCondition = "bSpawnBackAttachActor == true", EditConditionHides))
	FName BackAttachSocket = FName("holster_SpineL");

	UPROPERTY(EditAnywhere, Category=Equipment, meta = (EditCondition = "bSpawnBackAttachActor == true", EditConditionHides))
	FTransform BackAttachTransform;
};

UENUM(BlueprintType)
enum class ENeonWeaponMontageState:uint8
{
	FireOnceShoot,
	FireEndBreath,
	Reload,
	FireKickback,
	FireSway,
	Equip,
	UnEquip,
	ThrowGrenadePreThrow,	// 拔引线动画
	ThrowGrenadeHold,		// 持雷循环动画
	ThrowGrenade,			// 投掷动画
	GrenadeEquip,			// 装备手雷动画
	GrenadeUnEquip,			// 卸载手雷动画
	SegmentFireLastShoot,
};

USTRUCT(BlueprintType)
struct FNeonWeaponMontageInFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsMale = false;;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsAiming = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsProne = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsCrouch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	int32 HeroID = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ENeonWeaponMontageState MontageState = ENeonWeaponMontageState::FireOnceShoot;

	// Owner object for Chooser evaluation (for rewind debugger support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UObject> Owner = nullptr;
};

USTRUCT(BlueprintType)
struct FNeonSwitchWeaponMontageInFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsMale = false;;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsAiming = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	int32 HeroID = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	int32 WeaponID = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsProne = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsCrouch = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool bIsEquip = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer WeaponTagContainer;

	// Owner object for Chooser evaluation (for rewind debugger support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UObject> Owner = nullptr;
};

USTRUCT(BlueprintType)
struct FNeonWeaponMontageOutFilter
{
	GENERATED_USTRUCT_BODY()
};

// 子弹等级配置
USTRUCT(BlueprintType)
struct FNeonBulletLevelConfig
{
	GENERATED_BODY()

	// 子弹等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BulletLevel = 1;

	// 对应的道具ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemID = 50300101;

	// 伤害加成系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DamageMultiplier = 1.0f;

	//AttackLevel叠加值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 AttackLevelAdd = 0;
};

//当前枪弹匣的状态
USTRUCT(BlueprintType)
struct FNeonWeaponAmmo
{
	GENERATED_BODY()

	// 子弹等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BulletLevel = 1;

	// 对应的道具ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemID = 50300101;

	// 伤害加成系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DamageMultiplier = 1.0f;

	//AttackLevel叠加值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 AttackLevelAdd = 0;
};

// 武器使用子弹类型
UENUM(BlueprintType)
enum class ENeonWeaponBulletType : uint8
{
	Light,
	Heavy
};

UENUM(BlueprintType)
enum class EBreathTransitionMode : uint8
{
	Immediate  UMETA(DisplayName = "Immediate"),   // 直接使用曲线差值
	Spring     UMETA(DisplayName = "Spring"),      // 使用弹簧插值到目标
};

USTRUCT(BlueprintType)
struct FRealGunRecoilConfig
{
	GENERATED_BODY()

	/** 是否为累加模式，true为累加，false为替换 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Mode")
	bool bIsAdditive = false;
	
	//旋转原点偏移
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil")
	FVector RotationOffset = FVector::ZeroVector;
	
	// ================== 垂直后坐力核心配置 ==================
	/** 单次射击向上Roll的最小增量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Vertical")
	float MinRecoilRoll = 0.5f;

	/** 单次射击向上Roll的最大增量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Vertical")
	float MaxRecoilRoll = 1.2f;

	/** 垂直后坐力累计最大值，防止枪械抬升过度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Vertical")
	float MaxTotalRoll = 8.0f;

	// ================== 水平后坐力核心配置 ==================
	/** 单次射击左右Yaw的最小偏移 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Horizontal")
	float MinRecoilYaw = -0.3f;

	/** 单次射击左右Yaw的最大偏移 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Horizontal")
	float MaxRecoilYaw = 0.3f;

	/** 水平后坐力累计最大绝对值，防止枪械左右偏移过度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Horizontal")
	float MaxTotalYaw = 3.0f;

	// ================== 过渡动画配置 ==================
	/** 软后坐力响应速度：控制后坐力插值过渡快慢，值越大过渡越快 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation")
	float RecoilResponseSpeed = 12.0f;

	/** 回弹速度：控制后坐力回归原位的快慢 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation")
	float RecoverySpeed = 8.0f;

	/** 回弹冷却延迟：停止射击后多久开始自动回弹 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation")
	float RecoveryCooldown = 0.15f;

	/** 开火状态时间驱动的固定动画后坐力曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation|CurveDriven")
	TObjectPtr<UCurveVector> RecoilAnimCurve =nullptr;

	/** 开火状态时间驱动的固定动画后坐力曲线的 - 播放速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation|CurveDriven")
	float RecoilAnimCurvePlayRate = 1.f;

	/** 是否为单发模式 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealGunRecoil|Animation|CurveDriven")
	bool bSingleShotMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	float SingleShotModeStopVelocityTolerance = 1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	float SpringStiffness = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	float SpringCriticalDamping = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	float SpringMass = 1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	float TargetVelocityAmount = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	bool bEnableSpringClamp = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	FVector2D SpringMinClamp = FVector2D(-10.f, -10.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	FVector2D SpringMaxClamp = FVector2D(10.f, 10.f);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil|Spring")
	int32 InterruptSpringToTimeSampleCount = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGunRecoil")
	float ResetTimePositionTime = 0.1f;
};

//枪械程序动画呼吸曲线配置
USTRUCT(BlueprintType)
struct FBreathCurveConfig
{
	GENERATED_BODY()
	
	//呼吸表现曲线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	TObjectPtr<UCurveVector> BreathMoveCurve;
	
	//枪呼吸开关
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	bool bIsGunBreath = false;

	//相机呼吸开关
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	bool bIsCameraBreath = false;
	
	//枪呼吸幅度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	float BreathMoveAmplitude = 1.f;

	//呼吸播放速率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	float BreathMovePlayRate = 1.f;

	//相机呼吸幅度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath")
	float BreathCameraAmplitude = 1.f;
	
	// =================== 新增：过渡模式 ===================
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Transition")
	EBreathTransitionMode TransitionMode = EBreathTransitionMode::Immediate;

	// =================== 新增：弹簧参数（只在 Spring 模式下生效） ===================
	// 是否使用弹簧插值时进行 clamp
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring"))
	bool bEnableSpringClamp = false;

	// 弹簧刚度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring", ClampMin="0.0"))
	float SpringStiffness = 50.f;

	// 临界阻尼系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring", ClampMin="0.0"))
	float SpringCriticalDamping = 1.f;

	// 质量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring", ClampMin="0.001"))
	float SpringMass = 1.f;

	// 目标速度影响量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring", ClampMin="0.0"))
	float SpringTargetVelocityAmount = 1.f;

	// 最小 clamp（Pitch/Yaw/Roll）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring"))
	FVector SpringMinClamp = FVector(-15.f, -15.f, -15.f);

	// 最大 clamp（Pitch/Yaw/Roll）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Spring", meta=(EditCondition="TransitionMode==EBreathTransitionMode::Spring"))
	FVector SpringMaxClamp = FVector(15.f, 15.f, 15.f);

	// =================== 新增：停播时是否归零 ===================
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breath|Transition")
	bool bResetWhenStop = true;
};

//弹簧参数结构 ---- 太多地方用了 直接新增整个弹簧结构 后续新增功能可以用这个Struct
USTRUCT(BlueprintType)
struct FNeonSpringConfig
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float SpringStiffness = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float SpringCriticalDamping = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float SpringMass = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float TargetVelocityAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	bool bEnableSpringClamp = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	FVector2D SpringMinClamp = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	FVector2D SpringMaxClamp = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float RecoilStopVelocityTolerance = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recoil|Spring")
	float RecoilStopDistanceTolerance = 0.001f;
};

//枪械程序动画枪摆弹簧配置
USTRUCT(BlueprintType)
struct FGunSwayConfig
{
	GENERATED_BODY()
	
	
	
	//枪摆弹簧开关
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway")
	bool bIsGunSway = false;
	
	// //枪摆阻尼
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway")
	// float GunSwayDampingRatio = 0.5f;
	//
	// //枪摆平滑完成时间
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway")
	// float GunSwaySmoothingTime = 0.5f;

	//旋转枪摆的倍率 在角度计算完毕后会乘，所以最大值是max*rate
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Rotate")
	float GunSwayRollValueRate = 1.f;

	//旋转枪摆弹簧硬度/刚度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Rotate")
	float GunSwayRollStiffness = 0.5f;

	//旋转枪摆弹簧临界阻尼系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Rotate")
	float GunSwayRollCriticalDampingFactor =0.5f;
	
	//旋转枪摆弹簧目标速度应用量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Rotate")
	float GunSwayRollTargetVelocityAmount =0.5f;

	//旋转枪摆最大角度绝对值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Rotate", meta=(ClampMin="0.0", ClampMax="90.0"))
	float GunSwayRollMaxAbsValue = 30.f;



	
	
	//移动枪摆的倍率 在角度计算完毕后会乘，所以最大值是max*rate
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayRollValueRate = 0.f;
	
	//移动枪摆弹簧硬度/刚度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayRollStiffness = 0.5f;

	//移动枪摆弹簧临界阻尼系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayRollCriticalDampingFactor =0.5f;
	
	//移动枪摆弹簧目标速度应用量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayRollTargetVelocityAmount =0.5f;

	//移动枪摆最大角度绝对值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe", meta=(ClampMin="0.0", ClampMax="90.0"))
	float StrafeGunSwayRollMaxAbsValue = 30.f;




	//移动枪摆Yaw的倍率 在角度计算完毕后会乘，所以最大值是max*rate
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayYawValueRate = 0.f;
	
	//移动枪摆Yaw弹簧硬度/刚度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayYawStiffness = 0.5f;

	//移动枪摆Yaw弹簧临界阻尼系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayYawCriticalDampingFactor =0.5f;
	
	//移动枪摆Yaw弹簧目标速度应用量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe")
	float StrafeGunSwayYawTargetVelocityAmount =0.5f;

	//移动枪摆Yaw最大角度绝对值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GunSway||Strafe", meta=(ClampMin="0.0", ClampMax="90.0"))
	float StrafeGunSwayYawMaxAbsValue = 30.f;
};