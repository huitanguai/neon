#pragma once

#include <AK/SoundEngine/Common/AkTypes.h>
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "NeonBurnAreaManagerComp.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/UltimateLaunchInstanceBase.h"
#include "NeonSkillTrainLaser.generated.h"


class UAkComponent;
struct FStreamableHandle;
class ALyraCharacter;
class UNiagaraSystem;
class UNiagaraComponent;
class UNeonWeaponDataAsset;
class UGameplayEffect;
class UNeonShootWeaponInstance;
class UAkAudioEvent;
class UCurveFloat;
class ANeonTrainBase;
class UCameraShakeBase;
class APawn;
class UNeonLaserSkillDataAsset;
class ANeonCharacterBase;
class UNeonBurnAreaManagerComp;


/** 持续范围伤害激光炮 基类 */
UCLASS()
class NEONGAME_API ANeonSkillTrainLaser : public AUltimateLaunchInstanceBase
{
	GENERATED_BODY()

public:
	ANeonSkillTrainLaser();

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

	/** 发射激光 */
	UFUNCTION(BlueprintCallable)
	void LaunchLaser(FVector InEndPoint);

private:

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOnLaunchLaser(const FVector& InEndPoint);

	// 用于客户端表现
	void PlayLaunchEffects(const FVector& InEndPoint);
	
	/** 加载Niagara */
	void LoadNiagara(const TSoftObjectPtr<UNiagaraSystem> LaserNS, TObjectPtr<UNiagaraComponent>& LaserNC, bool bActivate = true);

	/** 更新跟踪点坐标 */
	void UpdateTraceLocation(float DeltaTime);

	void InterpClientTargetPoint(float DeltaTime);

	/** 客户端生成贴花 */
	void SpawnClientDecal(float CurrentTime);
	
	/** 更新火车炮台旋转角度 */
	void UpdateTrainFortRotation(float DeltaTime);

	void UpdateNiagaraPosition();

	/** 更新激光位置 */
	void UpdateLaserPosition(float DeltaTime);

	/** 动态刷新落点, 寻敌追踪逻辑 */
	void RefreshDropPoint(const FVector& DropPoint);

	/** 检测玩家是否在伤害范围内 */
	void DetectArea(float DeltaTime);

	/*** 执行爆炸逻辑 */
	void ExecuteExplosion();

	/** 构造伤害 */
	void MakeDamage(TSet<AActor*> DamageActors);

	/** 施加激光伤害 */
	void ApplyHitDamageToTarget(AActor* TargetActor, const FHitResult& HitResult);

	/** 施加爆炸伤害*/
	void ApplyExplosionDamageToTarget(AActor* TargetActor, const FHitResult& HitResult);

	/** 伤害衰减*/
	void CalculateDamageRatio(float Distance, float& OutDamageRatio) const;

	/** 解析玩家索引 */
	void ParsePlayerIdx();

	/** 播放镜头抖动效果 单次触发 
	 * @param: ShakeMode 相机抖动模式
	 * @param: ShakeInnerRadius 相机抖动影响范围-内圈半径
	 * @param: ShakeOuterRadius 相机抖动影响范围-外圈半径
	*/
	void PlayCamareShake(TSubclassOf<UCameraShakeBase> ShakeMode, float ShakeInnerRadius, float ShakeOuterRadius);

	/** 实时刷新相机抖动效果, 用于激光持续伤害 */
	void RefreshCamaraShake();

	/** 缓存火车实例 */
	void CacheNeonTrainInst();

#pragma region AsyncLoading
	void AsyncLoadComplete();

	void AsyncLoadAssets();

	TArray<FSoftObjectPath> AssetsToLoad;

	TSharedPtr<FStreamableHandle> StreamableHandle;

	UPROPERTY()
	TArray<TObjectPtr<UObject>> LoadedEffects;
#pragma endregion

#pragma region Config
public:
	/** 激光配置 */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	TObjectPtr<UNeonLaserSkillDataAsset> LaserConfig;

	/** 调试绘制 */
	UPROPERTY(EditDefaultsOnly, Category = "Config|Debug")
	bool bEnableDrawDebug = false;
#pragma endregion Config

private:
	// 激光起点
	UPROPERTY(Replicated)
	FVector StartPoint = FVector::ZeroVector;

	// 伤害终点 动态变化, 从DS同步到Client
	UPROPERTY(Replicated)
	FVector DamageEndPoint = FVector::ZeroVector;

	// 玩家索引
	UPROPERTY(Replicated)
	int64 PlayerUID = 0;

#pragma region Effect
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> LaserReadyNC;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> LaserJettingNC;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> LaserHitNC;
	
	// 轨道火车对象实例
	UPROPERTY()
	TObjectPtr<ANeonTrainBase> NeonTrainPtr;

	UPROPERTY(VisibleAnywhere, Category = "Audio")
	TObjectPtr<UAkComponent> AkComponent;

	// 镜头抖动实例指针
	UPROPERTY()
	TObjectPtr<UCameraShakeBase> CameraShakeInst;

	// 燃烧特效的目标对象
	TArray<TWeakObjectPtr<AActor>> BurnEffectTargets;
#pragma endregion 

	// 客户端激光位置，用于处理服务器帧数低时的卡顿问题
	UPROPERTY()
	FVector ClientDamageEndPoint = FVector::ZeroVector;

	// 累计时间
	float CumuTime = 0.0f;

	// 是否已爆炸
	bool bHasExploded = false;

	// 是否已抵达地面
	bool bHasArriveGround = false;

	// 是否在激光伤害范围以内
	bool bIsNearLaser = false;

	// 被追踪目标的位置
	FVector ServerTarget = FVector::ZeroVector;

	float AdditiveTime = 0.f;

	int32 LoopSoundID = AK_INVALID_PLAYING_ID;

	// 最近的追踪目标
	UPROPERTY()
	TWeakObjectPtr<ANeonCharacterBase> LargestTarget = nullptr;

#pragma region BurnArea
private:
	// 激光灼烧区域管理器组件
	UPROPERTY(EditAnyWhere, Category = "BurnMgrComp")
	TObjectPtr<UNeonBurnAreaManagerComp> BurnAreaMgrComp;

	// 灼烧区域配置
	UPROPERTY()
	FNeonSkillBurnConfig BurnConfig;

	// 构造灼烧区域配置
	void MakeBurnAreaConfig();

	// 创建燃烧区域
	void CreateBurnArea(FVector InLocation);

	// 前序贴花生成时间
	float LastDecalSpawnTime = 0.0f;

	// 前序贴花生成位置
	UPROPERTY()
	FVector LastDecalSpawnLocation;
#pragma endregion
};
