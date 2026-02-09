#pragma once


#include "CoreMinimal.h"
#include "AkAudioEvent.h"
#include "AI/NeonAICommon.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Blueprint/UserWidget.h"
#include "Equipment/NeonExplosionSystemStatics.h"
#include "NeonScanData.generated.h"

class UNeonScanComponent;
class UNiagaraSystem;
class ANeonCharacterBase;
class UAkAudioEvent;

UENUM(BlueprintType)
enum class EScanType : uint8
{
	WeakScan,
	HomingMissile,
};

/**
 * 储存Target和Target到玩家摄像机位置的距离, target理论上只同时存在一个
 */
USTRUCT(BlueprintType)
struct FTargetDistance
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> Target;

	UPROPERTY(BlueprintReadWrite)
	float Distance = 0;

	bool operator<(const FTargetDistance& Other) const {
		return Distance < Other.Distance;
	}
	
	bool operator==(const FTargetDistance& Other) const {
		return Target == Other.Target;
	}

	static uint32 GetTypeHash(const FTargetDistance& Key)
	{
		return ::GetTypeHash(Key.Target);
	}
};

USTRUCT(BlueprintType)
struct FNeon1002CommonConfig
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Launch")
	float LaunchInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Launch")
	int32 LaunchNum = 1;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Launch")
	TArray<FName> LaunchSockets;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Launch|Effect")
	TObjectPtr<UNiagaraSystem> MuzzleEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Launch|Effect")
	float EffectOffset = 0.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Launch|Effect")
	TObjectPtr<UAkAudioEvent> MuzzleSound;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Launch|Effect")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;
};

/**
 * 精准制导模式，扫描范围随着蓄力不断减少
 */
USTRUCT(BlueprintType)
struct FNeonHomingScanConfig
{
	GENERATED_BODY()

	// 扫描检测的最大距离（单位：厘米）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Scan")
	float ScanRange = 1000.f;

	// 扫描检测执行的时间间隔（单位：秒）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Scan")
	float ScanRate = 0.2f;
	
	// 屏幕内最大扫描半径比例 根据当前的屏幕窗口大小
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Scan")
	float MaxScanRatio = 1.f;

	// 扫描半径比例可以收缩到的最小比例
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Scan")
	float MinScanRatio = 0.2f;
	
	// 从最大半径逐渐收缩到最小半径所需时间（单位：秒）。达到最小半径后，仅锁定最靠近准星的目标。
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Scan")
	float ScanRadiusReductionTime = 2.f;
	
	// 对于中心位置不对的怪物，比如MB004，可手动配置中心位置！
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FName CenterOverrideSocket = NAME_None;
	
	// 发射的Projectile数目
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Launch")
	int32 NumProjectiles = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FNeon1002CommonConfig CommonConfig;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|UserWidget")
	TSubclassOf<UUserWidget> WhiteWidgetClass;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|UserWidget")
	TSubclassOf<UUserWidget> RedWidgetClass;

	// 锁定框音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UAkAudioEvent> LockingConfirmSound;

	// 扫描Loop音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UAkAudioEvent> ScanLoopSound;

	// HomingMissile 导弹Tag, 发射之后监听导弹Message 信息
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FGameplayTag ProjectileMessageTag;

	// 锁定框保底消失时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float LockingFrameMaxLifeTime = 5.f;
};

/**
 * 扫描需要的参数
 */
USTRUCT(BlueprintType)
struct FNeonScanConfig
{
	GENERATED_BODY()
	
	// 技能持续时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float Duration;
	
	// 最大同时锁定的目标数量，提供UI
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	int32 MaxLockedTargets = 3;

	// 扫描检测的最大距离（单位：厘米）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ScanRange = 1000.f; 

	// 扫描检测执行的时间间隔（单位：秒）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ScanRate = 0.4f;

	// 在这个范围内会显示扫描信息
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float ScanCircleShrinkRatio = 0.3f;

	// 仅允许最小此尺寸以上的怪物通过筛选
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	ENeonMonsterSizeType MinimumMonsterSize = ENeonMonsterSizeType::Small;

	// 当前技能的AbilityTag
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FGameplayTag AbilityTag;

	// Info Widget
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "UserWidget")
	TSubclassOf<UUserWidget> ScanWidgetClass;

	// 3D UI 缩放
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FVector ScanAnimWidgetScale = FVector(0.2f);

	// 弱点渐变时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	float WeaknessTransitionDuration = 1.f;

	// 弱点颜色强度
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (ClampMin = "0", ClampMax = "3"))
	float WeaknessMagnitude = 1.2f;
};

/**
 * Q2需要的参数
 */
USTRUCT(BlueprintType)
struct FNeonMarkConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FGameplayTag ProjectileMessageTag;

	// 增伤Buff持续时间。在武器里头也需要设置
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float BuffDuration = 10.f;

	// 相对于总体来说的技能CD减少
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float SkillReductionRatio = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FGameplayTag SkillCDReductionTag;

	// Could use bone name
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FName LaunchSocket;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TObjectPtr<UNiagaraSystem> LaserEffect;

	// 目标点特效
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TObjectPtr<UNiagaraSystem> AimPointEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FNeon1002CommonConfig CommonConfig;
};

/**
 * Q3需要的参数
 */
USTRUCT(BlueprintType)
struct FNeonConductConfig
{
	GENERATED_BODY()

	FNeonConductConfig()
	{
		DamageFalloffMultipliers.Add(-1.f);
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UNiagaraSystem> ExplosionEffect;

	
	// 爆炸音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UAkAudioEvent> ExplosionSound;

	// 预瞄效果
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UNiagaraSystem> AimPreviewEffect;

	// 锁定框音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UAkAudioEvent> AimPreviewSound;

	// 预瞄大小
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector AimPreviewScale = FVector::OneVector;

	// Z轴抬升
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float AimPreviewZOffset = 50.f;
	
	// 爆炸或者燃烧
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FGameplayTagContainer DamageTypeTags;

	// 传导速度 cm/s
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float ConductionSpeed = 500.f;

	// 传导半径 cm
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float ConductionRadius = 500.f;

	// 标记时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	float ConductDuration = 10.f;

	// 扫描半径
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float SkillRadius = 2000.f;

	// 爆炸
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Damage")
	FNeonExplosionParams ExplosionParams;

	// 伤害衰减系数，其中最后一项是大于等于当前受击次数的默认值。受击次数为0时，默认没有伤害衰减，也不会有伤害。
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Damage")
	TArray<float> DamageFalloffMultipliers;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;

	// Activation Tag
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FGameplayTag ConductTriggerTag;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	int32 ProjectileNumPerRound = 12;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	float LaunchInterval = 0.2;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TArray<FName> LaunchSockets;

	// Message Tag
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FGameplayTag ProjectileMessageTag;

	// UI Indicator numbers
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	int32 RandomIndicatorNumber = 2;

	// 指示器世界坐标随机半径
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	float IndicatorRadius = 100.f;

	// 每个目标点指示器的数目
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	int32 IndicatorNumber = 2;

	// UI Indicator bone name
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TArray<FName> BoneNames;

	// 是否显示扫描范围
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	bool bDebug = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FNeon1002CommonConfig CommonConfig;
};

USTRUCT(BlueprintType)
struct FAbilityTargetInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText WeakPointName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Description;
};

USTRUCT(BlueprintType)
struct FNeonScanData : public FTableRowBase
{
	GENERATED_BODY()

	// 以后也有可能锁角色！
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<ANeonCharacterBase> ActorClass;
	
	// 用这个！
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FAbilityTargetInfo TargetInfo;
};

UCLASS(BlueprintType)
class NEONGAME_API UXiaoYuAbilityConfig : public UDataAsset
{

	GENERATED_BODY()

public:
	// QE技能目标识别使用的物体碰撞通道，默认为Pawn，有需要请修改为NeonAIPawn
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "AbilityConfig")
	TArray<TEnumAsByte<ECollisionChannel>> ObjectType;
	
	// 弱点中心socket位置
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	FName WeaknessSocket = "Socket_ProjectileSpawn";
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AbilityConfig")
	TObjectPtr<UDataTable> ScanDataTable;

	// 候选的目标数目，这样可以扩大扫描范围，避免因为最近目标被阻挡不返回锁定数据。但是也会增加射线检测数量。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AbilityConfig")
	int32 CandidateK = 2;

	// 怪物材质变化的材质名字
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AbilityConfig")
	FName WeaknessMaterialParamName = FName("WeaknessProgress");
	
	// ********************* Weak Scan
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|WeakScan")
	FNeonScanConfig ScanConfig;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|WeakScan")
	float WeakScanSkillCD = 60.f;
	

	// ********************* Homing Missile
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|HomingMissile")
	FNeonHomingScanConfig HomingConfig;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|HomingMissile")
	float HomingMissileSkillCD = 60.f;

	// ********************* Mark
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Mark")
	FNeonMarkConfig MarkConfig;

	// ********************* Conduct
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Conduct")
	FNeonConductConfig ConductConfig;


	// ********************* Passive
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Passive")
	float PassiveSkillCD = 15.f;

	// Ability Asset Tag for Passive (Cooldown)
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Passive")
	FGameplayTag PassiveProjectileTag;

	// Ability Trigger Tag for Launch Projectile
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Passive")
	FGameplayTag PassiveTriggerTag;

	//  The kinds of damage that can trigger the passive ability!
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Passive")
	FGameplayTagContainer DamageTypeTags;

	// 被动发射位置 
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Passive")
	FName PassiveLaunchSocket = NAME_None;

	// Q技能语音1：未发现重型单位
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|WeakScan")
	TObjectPtr<UAkAudioEvent> Voice_ScanNotFound;

	// Q技能语音2：已发现重型单位
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|WeakScan")
	TObjectPtr<UAkAudioEvent> Voice_ScanFound;

	// 扫描开始声音
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|WeakScan")
	TObjectPtr<UAkAudioEvent> ScanStart;

	// 扫描结束声音
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|WeakScan")
	TObjectPtr<UAkAudioEvent> ScanEnd;

	// E技能语音1：锁定敌方
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|HomingMissile")
	TObjectPtr<UAkAudioEvent> Voice_HomingWeakness;

	// E技能语音2：锁定至敌方弱点
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|HomingMissile")
	TObjectPtr<UAkAudioEvent> Voice_Homing;

	// E技能语音2：CD 转好
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|HomingMissile")
	TObjectPtr<UAkAudioEvent> Voice_HomingReady;

	// 被动语音1：已命中弱点部位，导弹发射
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|Passive")
	TObjectPtr<UAkAudioEvent> Voice_Passive;

	// Q2语音1：标记到目标
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|Mark")
	TObjectPtr<UAkAudioEvent> Voice_MarkHit;

	// Q2语音2：目标死亡
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|Mark")
	TObjectPtr<UAkAudioEvent> Voice_MarkCharacterDeath;

	// Q2Mark语音3：CD 转好
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|Mark")
	TObjectPtr<UAkAudioEvent> Voice_MarkReady;

	// Q3语音：标记到目标
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig|Sound|Connect")
	TObjectPtr<UAkAudioEvent> Voice_ConnectHit;

	// Data Table bool, 会被修改捏
	UPROPERTY(Transient)
	bool bIsTargetDataMapInitialized = false;
	
	// 不要设置！通过DataTable初始化
	UPROPERTY(BlueprintReadOnly, Category = "AbilityConfig")
	TMap<TSubclassOf<AActor>, FAbilityTargetInfo> TargetDataMap;

	UFUNCTION(BlueprintPure, Category = "AbilityConfig|UserWidget")
	TSubclassOf<UUserWidget> GetScanWidgetClass(EScanType ScanType, bool bIsRed = false)
	{
		if (ScanType == EScanType::WeakScan)
		{
			return ScanConfig.ScanWidgetClass;
		}

		return bIsRed ? HomingConfig.RedWidgetClass : HomingConfig.WhiteWidgetClass;
	}

	// 从 DataTable 初始化扫描目标数据
	UFUNCTION(BlueprintCallable, Category = "AbilityConfig|TargetFilter")
	void InitTargetDataFromDataTable()
	{
		// Initialize Once
		if (!IsValid(ScanDataTable) || bIsTargetDataMapInitialized)
		{
			return;
		}
		TargetDataMap.Empty();
		bIsTargetDataMapInitialized = true;
		TArray<FName> RowNames = ScanDataTable->GetRowNames();

		for (const FName& RowName : RowNames)
		{
			const FNeonScanData* DataRow = ScanDataTable->FindRow<FNeonScanData>(RowName, TEXT("ScanDataTable in XiaoyuAbilityConfig"));
			if (DataRow && DataRow->ActorClass)
			{
				/*FAbilityTargetInfo Info;
				Info.DisplayName = DataRow->DisplayName;
				Info.Description = DataRow->Description;*/

				TargetDataMap.Add(DataRow->ActorClass, DataRow->TargetInfo);
			}
		}
	}
};

USTRUCT(BlueprintType)
struct FTargetScanTypes
{
	GENERATED_BODY()
	
	/** 是否等待 Outro 结束再删除 */
	UPROPERTY(BlueprintReadWrite)
	bool bPendingRemoval = false;

	UPROPERTY(BlueprintReadWrite)
	FVector2D CachedCenterLocation;

	UPROPERTY(BlueprintReadWrite)
	FVector2D CachedSocketLocation;

	UPROPERTY(BlueprintReadWrite)
	TSet<EScanType> ScanTypes;



	/*// 添加新的扫描类型
	void AddScanType(EScanType NewType)
	{
		ScanTypes.Add(NewType);
	}

	// 移除扫描类型
	bool RemoveScanType(EScanType Type)
	{
		return ScanTypes.Remove(Type) > 0;
	}

	// 是否包含某扫描类型
	bool HasScanType(EScanType Type) const
	{
		return ScanTypes.Contains(Type);
	}*/
};

/** Shape used to evaluate whether a world position is inside the scan area on screen. */
UENUM()
enum class ETargetScreenShape : uint8
{
	/** Circular area centered on the screen center. Ratio measured against the max viewport dimension. */
	Circle,
	/** Axis-aligned box centered on the screen center. Ratio applied separately to viewport width/height. */
	Box
};

/** Immutable parameters describing a single scan pass. */
struct FScanContext
{
	/** Screen shape to use when determining if a target is within the scan area. */
	ETargetScreenShape Shape;
	/** Size ratio of the scan area relative to the viewport. See shape notes for how the ratio is applied. */
	float Ratio = 1.f;
	/** Number of top targets (closest to screen center) to return. */
	int32 TopK = 1;
	/** Number of candidate targets to keep before final selection. 0 means use all valid targets. */
	int32 CandidateK = 0;
	/** If true, big monsters receive priority in selection when distances are comparable. */
	bool bPrioritizeBigMonster = false;
};




