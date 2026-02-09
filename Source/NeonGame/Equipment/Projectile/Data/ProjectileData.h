// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "AbilitySystem/Abilities/Hero/Hero1003/Bait/BaitExplosionData.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "ProjectileData.generated.h"

class UAnimMontage;
class UProjectileDefinition;
class UGameplayEffect;
class UNiagaraSystem;
class UStaticMesh;
class UAkAudioEvent;
class UCameraShakeBase;
class UCurveFloat;
class UProjectileFragment;

UENUM(BlueprintType)
enum class EGrenadeDetonationType : uint8
{
	Timer,
	Impact,
	ImpactTimer,
	Distance,
	//撞到角色或AI不要爆炸
	IgnoreCharacter UMETA(DisplayName = "Ignore Character")
};

UENUM(BlueprintType)
enum class EProjectileType : uint8
{
	Character_Skill      = 0 UMETA(DisplayName = "Character-Skill"),
	Character_Weapon     = 1 UMETA(DisplayName = "Character-Weapon"),
	Character_Projectile = 2 UMETA(DisplayName = "Character-Projectile"),
	
	Monster_Skill        = 5 UMETA(DisplayName = "Monster-Skill"),
	Monster_Weapon       = 6 UMETA(DisplayName = "Monster-Weapon"),
	Monster_Projectile   = 7 UMETA(DisplayName = "Monster-Projectile"),
	
};

UENUM(BlueprintType)
enum class EGrenadeForwardAxis : uint8
{
	Forward_X UMETA(DisplayName = "X Axis"),
	Forward_Y UMETA(DisplayName = "Y Axis"),
	Forward_Z UMETA(DisplayName = "Z Axis")
};

UENUM(BlueprintType)
enum class EGrenadeRotationDirection : uint8
{
	Clockwise UMETA(DisplayName = "Clockwise"),
	CounterClockwise UMETA(DisplayName = "Counter Clockwise")
};

UENUM(BlueprintType)
enum class EGrenadeRotationMode : uint8
{
	// 始终朝着速度方向
	AlignWithVelocity UMETA(DisplayName = "Align With Velocity"),
	// 自由旋转
	FreeRotation UMETA(DisplayName = "Free Rotation")
};

USTRUCT(BlueprintType)
struct FProjectileData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Definition")
	FString DevComment;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	TSoftObjectPtr<UStaticMesh> GrenadeMesh;

	// 投掷物定义类，可以直接在表格中配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	TSubclassOf<UProjectileDefinition> GrenadeDefinitionClass;

	//投掷物类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	EProjectileType ProjectileType = EProjectileType::Character_Weapon;
	
	// 球体半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (ClampMin = "0.0"))
	float SphereRadius = 16.f;

	// 摩擦系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (ClampMin = "0.0"))
	float FrictionCoefficient = 0.7f;

	// 弹性系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (ClampMin = "0.0"))
	float Restitution = 0.3f;

	// 投掷速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	float ThrowSpeed = 1000.0f;

	// 最大速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	float MaxSpeed = 5000.0f;

	// 重力比例
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	float GravityScale = 1.0f;

	// 模型朝向轴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	EGrenadeForwardAxis ForwardAxis = EGrenadeForwardAxis::Forward_Y;
	
	// 旋转模式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	EGrenadeRotationMode RotationMode = EGrenadeRotationMode::AlignWithVelocity;

	// 旋转速度（度/秒）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (ClampMin = "0.0"), meta = (EditCondition = "RotationMode == EGrenadeRotationMode::FreeRotation", EditConditionHides))
	float RotationRate = 360.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (EditCondition = "RotationMode == EGrenadeRotationMode::FreeRotation", EditConditionHides))
	EGrenadeRotationDirection RotationDirection = EGrenadeRotationDirection::Clockwise;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	uint8 bUseMeshScale : 1 = true;

	// 物品对应ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	FDataRegistryId ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Definition")
	FVector MeshScale = FVector(1.0f, 1.0f, 1.0f);
	
	bool IsProjectileFromMonster() const
	{
		switch (ProjectileType)
		{
		case EProjectileType::Monster_Skill:
		case EProjectileType::Monster_Weapon:
		case EProjectileType::Monster_Projectile:
			return true;
		default:
			return false;
		}
	}

	bool IsProjectileFromCharacter() const
	{
		switch (ProjectileType)
		{
		case EProjectileType::Character_Skill:
		case EProjectileType::Character_Weapon:
		case EProjectileType::Character_Projectile:
			return true;
		default:
			return false;
		}
	}
};

USTRUCT(BlueprintType)
struct FNeonBoneCheckData : public FTableRowBase
{
	GENERATED_BODY()

	// 目标蓝图类
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BoneCheck")
	TSoftClassPtr<AActor> TargetActorClass;

	// 需要检测的骨骼名称数组
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BoneCheck")
	TArray<FName> BoneNames;
};

UCLASS(config = Game, defaultconfig)
class UNeonBoneCheckSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonBoneCheckSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("BoneCheck");
	}

	UPROPERTY(config, EditAnywhere, Category = "Configuration")
	TSoftObjectPtr<UDataTable> BoneCheckDataTable;

	static const UNeonBoneCheckSettings* Get()
	{
		return GetDefault<UNeonBoneCheckSettings>();
	}
};

// 投掷物预瞄弹道可视化参数
USTRUCT(BlueprintType)
struct FGrenadePathConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	FName GrenadeID;

	/** 爆炸范围外的安全落点材质*/
	UPROPERTY(EditDefaultsOnly, Category = "DropPoint")
	TObjectPtr<UMaterialInterface> DecalMaterial;

	/** 安全落点贴花尺寸 */
	UPROPERTY(EditDefaultsOnly, Category = "SafeDrop")
	FVector SafeScale = FVector(1.0f, 1.0f, 1.0f);

	/** 安全落点贴花颜色 */
	UPROPERTY(EditDefaultsOnly, Category = "SafeDrop")
	FLinearColor SafeColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.5f);

	/** 危险落点贴花尺寸 */
	UPROPERTY(EditDefaultsOnly, Category = "DangerDrop")
	FVector DangerScale = FVector(1.0f, 1.0f, 1.0f);

	/** 危险落点贴花颜色 */
	UPROPERTY(EditDefaultsOnly, Category = "DangerDrop")
	FLinearColor DangerColor = FLinearColor(1.0f, 0.0f, 0.0f, 0.5f);

	/** 每Tick旋转的角度 */
	UPROPERTY(EditDefaultsOnly, Category = "Rotator")
	float RotatorAngle = 10.0f;

	/** 弹道轨迹特效 */
	UPROPERTY(EditDefaultsOnly, Category = "TrailEffect")
	TObjectPtr<UNiagaraSystem> PathNiagara;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InGrenadeID) const
	{
		return !GrenadeID.IsNone() && InGrenadeID==GrenadeID;
	}
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonGrenadePathData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Index0元素应为默认配置 */
	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	TArray<FGrenadePathConfig> PathDatas;

	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	TObjectPtr<UStaticMesh> SplineMesh;
	
	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	FVector2D SplineScale = FVector2D(1.f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	float SimTime = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	FVector DefaultSpawnPoint = FVector(5.0f, 0.f, 25.0f);
	
	UPROPERTY(EditDefaultsOnly, Category = "Trajectory")
	float CrouchRatio = 0.5f;


	FGrenadePathConfig GetSpecPathData(FName GrenadeID) const
	{
		if (const FGrenadePathConfig* PathData = PathDatas.FindByKey(GrenadeID))
		{	
			// 返回指定ID的配置
			return *PathData;
		}
		else if (!PathDatas.IsEmpty())
		{	
			// 返回Index0的默认配置
			return PathDatas[0];
		}
		return FGrenadePathConfig();
	};
};

USTRUCT()
struct FGrenadeSpecData
{
    GENERATED_BODY()

    float BaseDamage = 0.f;
    float HitImpulse = 0.f;
    int32 HitLevel = 0;
    float HitValue = 0.f;
    float Radius = 0.f;
    float DamageRatio = 0.f;
    float FriendlyDamageRatio = 0.f;
};

#pragma region Nuke
USTRUCT(BlueprintType)
struct FNukeDropPointMessage
{
	GENERATED_BODY()

	/** 玩家所处位置是否在爆炸范围内 */
	UPROPERTY(BlueprintReadWrite)
	bool bIsDanger = false;

	/** 玩家到预瞄落点的直线距离 */
	UPROPERTY(BlueprintReadWrite)
	float Dist = 0.0f;
};

USTRUCT(BlueprintType)
struct FNukeChargeProgressMessage
{
	GENERATED_BODY()

	/** 蓄力进度 */
	UPROPERTY(BlueprintReadWrite)
	float ChargeProgress = 0.0f;

	/** 蓄力开始标记 */
	UPROPERTY(BlueprintReadWrite)
	bool bStartCharging = false;

	/** 蓄力总时长 */
	UPROPERTY(BlueprintReadWrite)
	float MaxChargeTime = 1.0f;
};
#pragma endregion Nuke

UCLASS(BlueprintType)
class NEONGAME_API UNeonQuickThrowGrenadeDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TSubclassOf<AActor> GrenadeDisplayActorClass;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UAnimMontage> ThrowMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FGameplayTag ReleaseEventTag;
	
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FDataRegistryId GrenadeDataID;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool OverrideInEditor;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool HideReticleWidget = false;
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonThrowGrenadeDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UAnimMontage> ThrowMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UAnimMontage> ThrowIdleMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FGameplayTag ReleaseEventTag;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FGameplayTag HoldBackEventTag;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FVector GrenadeOffSet = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	TObjectPtr<UCurveFloat> AngleToSpeedCurve;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	float DiveThrowAngleGateDeg = 90;

	//准心控制
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool HideReticleWidget = false;

	//预测特效显示
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool bEnablePath = false;

	//debug line
	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (EditCondition = "bEnablePath", EditConditionHides))
	bool ShowDebug = false;
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonThrowBeaconDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FName AttachSocketName = NAME_None;
	
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FVector SpawnOffset;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	FGameplayTag ReleaseEventTag;

	//准心控制
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool bHideReticleWidget = false;

	//预测特效显示
	UPROPERTY(EditDefaultsOnly, Category = "Grenade")
	bool bEnablePath = false;

	//debug line
	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (EditCondition = "bEnablePath", EditConditionHides))
	bool ShowDebug = false;
};