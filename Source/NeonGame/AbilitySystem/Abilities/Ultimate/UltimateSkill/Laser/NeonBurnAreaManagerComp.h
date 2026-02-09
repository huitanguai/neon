#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "NeonBurnAreaManagerComp.generated.h"

class UDecalComponent;
class UMaterialInterface;
class UNiagaraSystem;
class UNiagaraComponent;


// 灼烧区域配置参数
USTRUCT(BlueprintType)
struct FNeonSkillBurnConfig
{
	GENERATED_BODY()

	// 激光灼烧贴花材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UMaterialInterface> TrackDecal;

	// 贴花外形尺寸
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector DecalSize = FVector::ZeroVector;

	// 贴花特效消退开始延迟
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DecalFadeStartDelay = 1.f;

	// 贴花特效消退持续时长
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DecalFadeDuration = 1.f;

	// 灼烧火焰粒子特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UNiagaraSystem> BurnFireNS;

	// 火焰随机分布种子, 取值0到1
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RandomSeed = 0.5f;

	// 火焰数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpawnCount = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;

	// 灼烧区域Buff
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBuffConfig BurnAreaBuff;
};


// 灼烧区域结构体
USTRUCT(BlueprintType)
struct FNeonSKillBurnArea
{
	GENERATED_BODY()

	// 燃烧区域中心点
	UPROPERTY(BlueprintReadWrite)
	FVector Location;

	// 燃烧区域旋转角度
	UPROPERTY(BlueprintReadWrite)
	FRotator Rotation = FRotator::ZeroRotator;

	// 贴花随机缩放系数
	UPROPERTY(BlueprintReadWrite)
	float RandomScale = 1.0f;

	// 剩余作用时长
	UPROPERTY(BlueprintReadWrite)
	float RemainingLifetime;

	// 灼烧特效贴花实例
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<UDecalComponent> BurnDecalInst;

	// 火焰粒子特效实例
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<UNiagaraComponent> BurnFireNC;
};


// 灼烧区域管理组件
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonBurnAreaManagerComp : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonBurnAreaManagerComp();

	// 传入相关配置
	void SetBurnAreaConfig(const FNeonSkillBurnConfig& InBurnConfig);

	// 初始化灼烧区域: 生成贴花、射线检测
	UFUNCTION(BlueprintImplementableEvent)
	void InitBurnArea(const FVector& Location, const FRotator& Rotation, float InRandomScale=1.0f);

	// 全局燃烧区域配置
	UPROPERTY(BlueprintReadWrite)
	FNeonSkillBurnConfig BurnConfig;

	// 灼烧区域缓存
	UPROPERTY(BlueprintReadWrite)
	TArray<FNeonSKillBurnArea> BurnAreas;
};