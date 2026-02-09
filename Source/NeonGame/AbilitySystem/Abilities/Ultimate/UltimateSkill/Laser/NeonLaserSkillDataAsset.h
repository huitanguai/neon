#pragma once

#include "Buff/BuffItem/NeonBuffBase.h"
#include "CoreMinimal.h"
#include "Character/NeonCharacterDefines.h"
#include "Engine/DataAsset.h"
#include "NeonLaserSkillDataAsset.generated.h"


class UAkAudioEvent;
class UNiagaraSystem;
class UCameraShakeBase;


/**
 * 火车激光特效与伤害基本配置
 */
UCLASS(BlueprintType, Blueprintable, Category="NeonTrainLaser")
class  UNeonLaserSkillDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
#pragma region Ready
	// 预瞄效果延迟时间 [准备]
	UPROPERTY(EditAnywhere, Category = "Ready")
	float DelayTime = 1.0f;

	// 激光预瞄特效 [准备]
	UPROPERTY(EditDefaultsOnly, Category = "Ready|Effect")
	TSoftObjectPtr<UNiagaraSystem> LaserReadyNS;

	// 激光预瞄音效，在激光处生成
	UPROPERTY(EditDefaultsOnly, Category = "Ready|Audio")
	TSoftObjectPtr<UAkAudioEvent> LaserIntroSound;
#pragma endregion Ready

#pragma region Continuous
	// 圆柱体半径
	UPROPERTY(EditAnywhere, Category = "Continuous|Detect")
	float CylinderRadius = 500.0f;

	// 圆柱体高度
	UPROPERTY(EditAnywhere, Category = "Continuous|Detect")
	float CylinderHeight = 1000.0f;

	// 球体半径
	UPROPERTY(EditAnywhere, Category = "Continuous|Detect")
	float SphereRadius = 800.0f;

	// 激光持续时间
	UPROPERTY(EditAnywhere, Category = "Continuous|Damage")
	float DamageDuration = 10.0f;

	// 激光伤害间隔时间
	UPROPERTY(EditAnywhere, Category = "Continuous|Damage")
	float DamageInterval = 0.2f;

	// 激光持续伤害配置
	UPROPERTY(EditAnywhere, Category = "Continuous|Damage")
	FNeonUnifiedDamageConfig ContinueDamageConfig;

	// 激光喷射特效
	UPROPERTY(EditAnywhere, Category = "Continuous|Effect")
	TSoftObjectPtr<UNiagaraSystem> LaserJettingNS;

	// 激光灼烧特效
	UPROPERTY(EditAnywhere, Category = "Continuous|Effect")
	TSoftObjectPtr<UNiagaraSystem> LaserHitNS;

	// 激光循环音效
	UPROPERTY(EditDefaultsOnly, Category = "Continuous|Audio")
	TSoftObjectPtr<UAkAudioEvent> LaserLoopSound;

	// 持续伤害镜头抖动效果配置
	UPROPERTY(EditAnywhere, Category = "Continuous|CameraShake")
	TSubclassOf<UCameraShakeBase> HitCameraShake;

	// 持续伤害镜头抖动外圈半径
	UPROPERTY(EditAnywhere, Category = "Continuous|CameraShake")
	float HitShakeRadius = 1000.0f;
#pragma endregion Continuous

#pragma region Explosion
	// 爆炸内圈半径
	UPROPERTY(EditAnywhere, Category = "Explosion|Detect")
	float InnerRadius = 500.0f;

	// 爆炸外圈半径
	UPROPERTY(EditAnywhere, Category = "Explosion|Detect")
	float ExplosionRadius = 1000.0f;

	// 爆炸伤害衰减曲线
	UPROPERTY(EditAnywhere, Category = "Explosion|Damage")
	TSoftObjectPtr<UCurveFloat> AttenuationCurve;

	// 爆炸伤害配置
	UPROPERTY(EditAnywhere, Category = "Explosion|Damage")
	FNeonUnifiedDamageConfig ExplosionDamageConfig;

	// 激光爆炸音效
	UPROPERTY(EditAnywhere, Category = "Explosion|Audio")
	TSoftObjectPtr<UAkAudioEvent> LaserExplosionSound;

	// 激光爆炸特效 [爆炸]
	UPROPERTY(EditAnywhere, Category = "Explosion|Niagara")
	TSoftObjectPtr<UNiagaraSystem> LaserExplosionNS;

	// 爆炸镜头抖动效果配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion|CameraShake")
	TSubclassOf<UCameraShakeBase> ExplosionCameraShake;

	// 爆炸镜头抖动外圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion|CameraShake")
	float ExplosionShakeRadius = 1000.0f;
#pragma endregion Explosion

#pragma region Buff
	// 是否应用Buff
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buff")
	bool bIsApplyBurnBuff = false;

	// 激光灼烧buff
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buff", meta = (EditCondition = "bIsApplyBurnBuff"))
	FBuffConfig LaserBuffConfig;
#pragma endregion Buff

	// 碰撞检测对象类型
	UPROPERTY(EditDefaultsOnly, Category = "Config|Damage")
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;

	// 确认音效，在主角身上播放
	UPROPERTY(EditDefaultsOnly, Category = "Config|Audio")
	TSoftObjectPtr<UAkAudioEvent> LaserConfirmSound;

	// 角色语音，仅在主控端播放
	UPROPERTY(EditDefaultsOnly, Category = "Config|Audio")
	TSoftObjectPtr<UAkAudioEvent> LaserVoiceSound;

#pragma region Track
	// 持续追踪模式: 激光生成后, 按既定规则追踪目标, 若目标死亡, 则追踪下一个
	// 单次最终模式: 激光生成后, 只追踪最初锁定的目标, 如果目标死亡则停止追踪
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Track|Mode")
	bool bMultiTracking = false;

	// 激光追踪速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Track|Lock")
	float LockMoveSpeed = 1000.0f;

	// 激光追踪锁定半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Track|Lock")
	float LockRadius = 2000.0f;

	// 激光追踪锁定圆柱体半高
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Track|Lock")
	float LockHigh = 3000.0f;

	// 激光灼烧 贴花材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	TSoftObjectPtr<UMaterialInterface> TrackDecal;

	// 贴花外形尺寸
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	FVector DecalSize = FVector(128.0f, 256.0f, 256.0f);

	// 贴花特效消退开始延迟
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float DecalFadeStartDelay = 1.f;

	// 贴花特效消退持续时长
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float DecalFadeDuration = 1.f;

	// 贴花随机缩放系数(左区间)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float MinRandomScale = 0.8f;

	// 贴花随机缩放系数(右区间)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float MaxRandomScale = 1.2f;

	// 贴花生成时间间隔, 单位为秒
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float DecalSpawnTimeInterval = 0.5f;

	// 贴花生成距离间隔比例, 单位为米
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Decal")
	float DecalSpawnDistInterval = 0.9f;

	// 灼烧火焰粒子特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Niagara")
	TSoftObjectPtr<UNiagaraSystem> BurnFireNS;

	// 火焰随机分布种子, 取值0到1
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Niagara")
	float RandomSeed = 0.5f;
	
	// 火焰数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Niagara")
	float SpawnCount = 1.0f;

	// 灼烧区域Buff
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track|Buff")
	FBuffConfig BurnAreaBuff;
#pragma endregion Track
};
