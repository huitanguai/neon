#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Curves/CurveFloat.h"
#include "Engine/EngineTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DeveloperSettings.h"
#include "Character/NeonCharacterDefines.h"
#include "ReferenceSkeleton.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "AI/NeonAICommon.h"
#include "Misc/NetworkGuid.h"
#include "AISystem.h"

// Chooser-related includes (editor-only)
#if WITH_EDITORONLY_DATA
#include "Chooser.h"
#include "IChooserParameterBase.h"
#include "ChooserPropertyAccess.h"
#include "OutputStructColumn.h"
#endif

#include "NeonHitCommon.generated.h"

#define HIT_WITH_NEW_PLAN 1 // 是否启用新方案，新方案改造了网络同步，支持断线重连；优化了部位定义

struct FNeonAIConditionMontageConfig;
class UNiagaraSystem;
class USkeletalMesh;
class UMaterialInterface;
class UAnimMontage;
class UHitReactionComponent;
class AActor;
class UAkAudioEvent;
class UChooserTable;
class UMaterialInstanceDynamic;

// 定义受击特效类型
UENUM(BlueprintType)
enum class EHitReactionEffectType : uint8
{
	NormallyHit						   UMETA(DisplayName = "普通受击特效"),
	BodyDismember					   UMETA(DisplayName = "断肢特效"),
	BloodDrippingAfterBodyDismember    UMETA(DisplayName = "断肢后的滴血特效"),
	BodyDestory						   UMETA(DisplayName = "部位破坏时对应部位隐藏的特效"),
	BloodSplatter					   UMETA(DisplayName = "部位破坏后溅血特效"),
	ArmorBroken						   UMETA(DisplayName = "部位破坏时对应部位破甲的特效"),
	DeathExplode					   UMETA(DisplayName = "死亡时触发的爆炸特效"),
	DeathElectric					   UMETA(DisplayName = "电击死亡特效"),
	Max								   UMETA(DisplayName = "无特效"),
};

// 定义受击贴花类型
UENUM(BlueprintType)
enum class EHitReactionDecalType : uint8
{
	NormallyHit        UMETA(DisplayName = "普通受击贴花"),
	ExplosionDamage    UMETA(DisplayName = "爆炸伤害贴花")
};

// 定义受击音效类型
// 定义断肢类型
UENUM(BlueprintType)
enum class EDismemberPartType : uint8
{
	MainBody		UMETA(DisplayName = "主体"),
	Part			UMETA(DisplayName = "局部"),
};

UENUM(BlueprintType)
enum class EHitReactionSoundType : uint8
{
	//NormallyHit						   UMETA(DisplayName = "普通受击音效"), // 音效走的武器那边逻辑，这里只考虑特殊部位逻辑
	BodyDismember					   UMETA(DisplayName = "断肢音效"),
	BodyDestory						   UMETA(DisplayName = "部位破坏时对应部位隐藏的音效"),
	ArmorBroken						   UMETA(DisplayName = "部位破坏时对应部位破甲的特效"),
};


// 受击特效配置
USTRUCT(Blueprintable)
struct FHitReactionEffectInfo
{
	GENERATED_BODY()

	// 特效类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionEffectInfo")
	EHitReactionEffectType HitReactionEffectType;

	// 特效资源 【支持配置多个随机】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionEffectInfo")
	TArray<TObjectPtr<UNiagaraSystem>> NiagaraEffects;

	// 随机缩放最小值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionEffectInfo")
	float EffectScaleValueMin = 0.8f;

	// 随机缩放最大值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionEffectInfo")
	float EffectScaleValueMax = 1.2f;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const EHitReactionEffectType& InHitReactionEffectType) const
	{
		return HitReactionEffectType == InHitReactionEffectType;
	}
};

// 受击贴花配置
USTRUCT(Blueprintable)
struct FHitReactionDecalInfo
{
	GENERATED_BODY()

	// 特效类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionDecalInfo")
	EHitReactionDecalType HitReactionDecalType;

	// 材质实例资源，支持多个贴花进行随机
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionDecalInfo")
	TArray<TObjectPtr<UMaterialInterface>> DecalMaterials;

	// 贴花大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionDecalInfo")
	FVector DecalSize = FVector(30.0f, 48.0f, 48.0f);

	// 贴花生命周期
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionDecalInfo")
	float DecalLifespan = 25.0f;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const EHitReactionDecalType& InHitReactionDecalType) const
	{
		return HitReactionDecalType == InHitReactionDecalType;
	}
};

// 受击音效配置
USTRUCT(Blueprintable)
struct FHitReactionSoundInfo
{
	GENERATED_BODY()

	// 音效类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionSoundInfo")
	EHitReactionSoundType HitReactionSoundType;

	// AK音效资源 for 对应类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> HitAkEvent;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const EHitReactionSoundType& InHitReactionSoundType) const
	{
		return HitReactionSoundType == InHitReactionSoundType;
	}
};

// Hit Reaction Effects info
USTRUCT(BlueprintType)
struct FHitReactionEffects
{
	GENERATED_BODY()

	// Whether enable normal hit effect
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReaction")
	//bool bEnableHitEffect = false;

	// 特效相关配置信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReaction")
	TArray<FHitReactionEffectInfo> HitReactionEffectInfos;

	// 贴花相关配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReaction")
	TArray<FHitReactionDecalInfo> HitReactionDecalInfos;

	// 受击音效相关配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReaction")
	TArray<FHitReactionSoundInfo> HitReactionSoundInfos;

	FHitReactionEffects()
	{
		
	}
};


//USTRUCT for body parts info, include health value and damage ratio
USTRUCT(Blueprintable)
struct FReplaceDestoriedBodyPartInfo
{
	GENERATED_BODY()

	// 伤害倍率系数 作用于血量计算 Damage multiplier if this bodypart is hit. eg: "1.0"->100%, "1.2->120%", "0"=Invulnerable.
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	//float DamageMultip = 1.f;

	// 伤害倍率系数 作用于部位血量计算
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	float PartDamageMultip = 1.f;

	// 伤害倍率系数 作用于主体血量计算
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	float MainDamageMultip = 1.f;

	// 护甲等级 The defense level of Armor.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (ClampMin = "0", UIMin = "0"))
	int32 ArmorLevel = 0;

	// 要替换的部位材质 Key: FName MaterialSlotName, Value : ReplaceMeshMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	TMap<FName, TObjectPtr<UMaterialInterface>> ReplaceMeshMaterials;

	// 要替换的物理材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	TObjectPtr<UPhysicalMaterial> ReplacePhysicalMaterial = nullptr;

	// 是否触发破甲特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo")
	bool IsTriggerArmorBrokenEffect = false;

	// 要触发的破甲特效
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "IsTriggerArmorBrokenEffect", EditConditionHides = true))
	//TObjectPtr<UNiagaraSystem> ArmorBrokenEffect = nullptr;

	// 触发破甲特效的相对骨骼名 在某个骨骼位置+位置偏移 作为特效播放的位置 [如果缺省：对于单独部位，会默认使用部位配置的骨骼名、对于组合部位，会自动使用组合部位的第一个骨骼名]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "IsTriggerArmorBrokenEffect", EditConditionHides = true))
	FName ArmorBrokenEffectSocketName;

	// 破甲特效的位置偏移
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "IsTriggerArmorBrokenEffect", EditConditionHides = true))
	FVector ArmorBrokenEffectLocationOffset = FVector::ZeroVector;

	// 破甲特效的缩放大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "IsTriggerArmorBrokenEffect", EditConditionHides = true))
	float ArmorBrokenEffectScaleValue = 1.0f;

	// 是否对破甲特效进行随机旋转
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "IsTriggerArmorBrokenEffect", EditConditionHides = true))
	bool ArmorBrokenEffectRandRotation = true;

	// 非随机旋转条件下，破甲特效的旋转偏移量，相对组合部位中配置的Destory骨骼
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDestoriedBodyPartInfo", meta = (EditCondition = "!ArmorBrokenEffectRandRotation", EditConditionHides = true))
	FRotator ArmorBrokenEffectRotationOffset = FRotator::ZeroRotator;
};

// 简单的MaterialMask信息
USTRUCT(BlueprintType)
struct FMaterialMaskSimpleInfo
{
	GENERATED_BODY()

	// 对应的材质MaskID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName TargetMaterialMaskIDName;

	// 材质MaskID变化时目标权重[默认是1，为了便于策划自己调效果，这里加一个可自定义的权重]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TargetMaterialMaskIDWeight = 1.0f;
};

// 部位材质Mask通道基础信息
USTRUCT(Blueprintable)
struct FMaterialMaskConfigInfo
{
	GENERATED_BODY()

	// 对应的材质名称（可以用美术文档里面的材质球名称）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MaterialMaskConfig")
	FString TargetMaterialName;

	// 对应的要修改MaterialMaskID信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MaterialMaskConfig")
	TArray<FMaterialMaskSimpleInfo> MaterialMaskIDInfos;
};

// 断肢配置信息
USTRUCT(Blueprintable)
struct FDismemberPartInfo
{
	GENERATED_BODY()

	// 配置预置的对应断肢骨骼Mesh 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	TObjectPtr<USkeletalMesh> DismemberPartMesh;

	// 附加的冲量大小，伤害源冲量+附加冲量=最后作用到断肢部位上的冲量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	float OverlayDismemberImpulse = 200.0f;

	// 冲量在一定锥形角度范围内进行随机
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	float ImpulseConeAngleOffset = 30.0f;

	// 断肢时是否直接触发对应等级的受击动画，默认为空则不触发
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	FString TriggerHitLevelWhenDismembered;

	// 部位断肢事件Tag Sending GameplayEvent when bodypart was broken
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo", meta = (Categories = "Monster.Injured"))
	FGameplayTag DismemberedEventTag;

	// 触发肢体断肢时，对应的被断肢Socket，对于组合部位，只需要填父节点即可，[如果缺省：对于单独部位，会默认使用部位配置的骨骼名，对于组合部位，会自动使用组合部位的第一个骨骼名]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	FName DismemberSocketName;

	// 是否触发断肢接口部位材质替换 【只有新怪才需要此功能】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	bool bShouldReplaceSeveredLimbMaterial = false;

	// 要替换的部位材质 Key: FName MaterialSlotName, Value : ReplaceMeshMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	TMap<FName, TObjectPtr<UMaterialInterface>> ReplaceMeshMaterials;

	// 是否在断肢处播放滴血特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo")
	bool bPlayBloodDripping = false;

	// 【美术新方案】此次部位断肢要触发的材质MaskID变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	TArray<FMaterialMaskConfigInfo> MaterialMaskConfigInfos;
};

USTRUCT(Blueprintable)
struct FBoneSocketWithMaterialSlot
{
	GENERATED_BODY()

	// 骨骼名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocketWithMaterialSlot")
	FName SocketName;

	// 正常状态下的材质插槽名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocketWithMaterialSlot")
	FName NormalMeshMaterialSlotName;

	// 部位破坏时触发溅血特效的骨骼插槽 [需自行添加溅血插槽]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocketWithMaterialSlot")
	FName DismemberMeshMaterialSlotName;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InSocketName) const
	{
		return SocketName == InSocketName;
	}
};

// 断肢时相关变化的部位信息
USTRUCT(Blueprintable)
struct FReplaceDismemberPartInfo
{
	GENERATED_BODY()

	// 配置对应的骨骼和材质插槽 【默认情况下程序上会自动检索，这里可以配置额外检索不到的】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	TArray<FBoneSocketWithMaterialSlot> BoneSocketWithMaterialSlots;

	// 正常显示状态的检索关键字
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	FString NormalStateSearchKeyword = FString("DISM");

	// 正常显示状态下的材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	TObjectPtr<UMaterialInterface> VisableStateMaterial= nullptr;

	// 断肢显示状态的检索关键字
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	FString GoreStateSearchKeyword = FString("GORE");

	// 隐藏状态下的材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ReplaceDismemberPartInfo")
	TObjectPtr<UMaterialInterface> InvisableStateMaterial = nullptr;
};

// 部位破坏-隐藏骨骼时相关信息
USTRUCT(Blueprintable)
struct FHideDestoriedBodyPartInfo
{
	GENERATED_BODY()

	// 触发部位破坏的时候要隐藏的骨骼名，如果是父子节点，只需要配置父节点隐藏即可 [如果缺省：对于单独部位，会默认使用部位配置的骨骼名；对于组合部位，会自动使用组合部位的第一个骨骼名]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HideDestoriedBodyPartInfo")
	TArray<FName> HideBoneNames;

	// 部位破坏的时候是否触发溅血特效 [需自行添加溅血插槽]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HideDestoriedBodyPartInfo")
	bool bTriggerBloodSplatterWhenDestroyed = false;

	// 部位破坏时触发溅血特效的骨骼插槽 [需自行添加溅血插槽]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HideDestoriedBodyPartInfo", meta = (EditCondition = "bTriggerBloodSplatterWhenDestroyed", EditConditionHides = true))
	TArray<FName> BloodSplatterSocketNames;
};

// 部位破坏配置信息
USTRUCT(Blueprintable)
struct FDestoriedPartInfo
{
	GENERATED_BODY()

	// 部位破坏的时候是否需要做相关表现效果【如果重载部位破坏事件，则可以关闭此配置中的表现效果】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo")
	bool bEnableDestructionEffects = true;

	// 部位破坏事件，主要是为了boss01服务的，可以做超过8个断肢的部位破坏动画功能
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DismemberPartInfo", meta = (Categories = "Monster.Injured"))
	FGameplayTag DestroyedEventTag;

	// 部位破坏的时候是否隐藏部位
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo")
	bool bHideBoneWhenDestroyed = true;

	// 部位破坏的时候是否触发部位隐藏和溅血效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo", meta = (EditCondition = "bEnableDestructionEffects && bHideBoneWhenDestroyed", EditConditionHides = true))
	FHideDestoriedBodyPartInfo HideDestoriedBodyPartInfo;

	// 部位破坏的时候是否破甲效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo", meta = (EditCondition = "bEnableDestructionEffects && !bHideBoneWhenDestroyed", EditConditionHides = true))
	bool bArmorBrokenWhenDestroyed = false;

	// 部位破坏的时候触发的部位参数替换
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo", meta = (EditCondition = "bArmorBrokenWhenDestroyed", EditConditionHides = true))
	FReplaceDestoriedBodyPartInfo ReplaceBodyPartHitInfo;

	// 【美术新方案】此次部位破坏要触发的材质MaskID变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DestoriedPartInfo")
	TArray<FMaterialMaskConfigInfo> MaterialMaskConfigInfos;
};

//USTRUCT for body parts info, include health value and damage ratio
USTRUCT(Blueprintable)
struct FBodyPartHitInfo
{
	GENERATED_BODY()

	// 部位最大血量 Max health val of this body part. eg: "100.0"
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	float MaxHealth = 100.f;

	// 伤害倍率系数 作用于血量计算
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	//float DamageMultip = 1.f;

	// 对部位血量的伤害倍率系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	float PartDamageMultip = 1.f;

	// 对主体血量的伤害倍率系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	float MainDamageMultip = 1.f;

	// 受击倍率系数 仅作用于受击动画反馈. [如果在组合部位配置中，小于0则表示不重载单体部位配置]
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	//float HitMultip = 1.f;

	// 护甲等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	int32 ArmorLevel = 0;

	// 护甲血量 [护甲层的血量值，破甲前需要打掉的血量]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	float ArmorHealth = 0.f;

	// 护甲伤害系数 [打在护甲上的伤害倍率，影响护甲血量扣除]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0"))
	float ArmorDamageMultiplier = 1.f;

	// 扛爆炸伤害系数 [接收爆炸伤害=（1-扛爆炸伤害系数）*爆炸物伤害]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0", ClampMax = "1", UIMax = "1"))
	float ExplosionResistanceFactor = 0.0f;

	// 当前部位是否是弱点部位【血量为0时导致主体死亡】【组合部位会覆盖单体部位对应配置】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	bool bWeakPoint = false;

	// 当前部位是否是主体部位【如果整个怪没有主体部位，则每个部位的受击都会传导给总血量；如果有主体部位，则只有标记了主体部位的部位才会做总血量传导】【组合部位会覆盖单体部位对应配置】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	bool bMainPart = false;
	
	// 肢体部位能否破坏, 破坏和断肢不一样，没有肢体飞出，被破坏的部位会隐藏，并播放对应的特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	bool bCanBeDestroyed = false;

	// 肢体部位部位时相关配置信息，可以部位破坏隐藏，或者破甲导致材质替换
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (EditCondition = "bCanBeDestroyed", EditConditionHides = true))
	FDestoriedPartInfo DestoriedPartInfo;
	
	// 肢体部位能否断肢,抛出OnBodyPartBroken事件【组合部位会覆盖单体部位对应配置】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	bool bCanBeDismembered = false;

	// 断肢触发血量阈值 [部位血量低于此值时可以触发断肢，0表示血量为0时才能断肢]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (EditCondition = "bCanBeDismembered", EditConditionHides = true, ClampMin = "0", UIMin = "0"))
	float DismemberHealthThreshold = 0.f;

	// 断肢时对应的肢体信息和冲量反馈信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (EditCondition = "bCanBeDismembered", EditConditionHides = true))
	FDismemberPartInfo DismemberPartInfo;

	// 是否重载受击特效，【如果重载了某种类型特效，则被击中此部位时使用重载的特效】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	bool bOverrideHitReactionEffect = false;

	// 需要重载的相关特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (EditCondition = "bOverrideHitReactionEffect", EditConditionHides = true))
	FHitReactionEffects OverrideHitReactionEffects;

	// 爆炸伤害反馈信息【美术新方案：采用MaskID取代之前的Morph方案】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo")
	TArray<FMaterialMaskConfigInfo> ExplosionHitFeedbacks;

	FBodyPartHitInfo() 
	{
	}
};


//USTRUCT 单独部位配置 for body parts array, include health value and BodyPartHitInfo
USTRUCT(Blueprintable)
struct FBodyPartInfo
{
	GENERATED_BODY()

	// 自定义部位命名，主要用来做一个标记 Use this variable to identify parts. This will not affect the process so use the name you want(eg "Left Hand")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartInfo")
	FName CustomBodyPartName;

	// 骨骼名称,需和骨架上的命名严格一致 socket of skeleton asset (eg: "hand_l")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartInfo")
	FName SocketName;

	// 部位伤害相关信息 BodyPartHitInfo
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartInfo")
	FBodyPartHitInfo HitInfo;

	/** 是否参与被动技能「部位血量阈值触发」；开启后该部位血量低于下方百分比时可触发被动 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartInfo|PassiveThreshold")
	bool bEnablePassiveThreshold = false;

	/** 被动触发阈值：该部位剩余血量百分比低于此值时触发（0~100），仅当启用被动血量阈值时有效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartInfo|PassiveThreshold", meta = (EditCondition = "bEnablePassiveThreshold", EditConditionHides = true, ClampMin = "0", ClampMax = "100", UIMin = "0", UIMax = "100"))
	float PassiveThresholdPercent = 30.f;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InSocketName) const
	{
		return !InSocketName.IsNone() && InSocketName == SocketName;
	}
};


// 断肢Socket和Event Tag
USTRUCT(Blueprintable)
struct FDismemberedSocketEvent
{
	GENERATED_BODY()

	// 骨骼名称,需和骨架上的命名严格一致 socket of skeleton asset (eg: "hand_l")
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName SocketName;

	// 部位断肢信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FDismemberPartInfo DismemberPartInfo;
};


// Destroyed Socket 和 Event Tag
USTRUCT(Blueprintable)
struct FDestroyedSocketEvent
{
	GENERATED_BODY()

	// 骨骼名称,需和骨架上的命名严格一致 socket of skeleton asset (eg: "hand_l")
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName SocketName;

	// 部位断肢事件 Sending GameplayEvent when bodypart was broken
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag DestroyedEventTag;
};


// 组合部位配置，组合部位中配置会覆盖单独部位配置
USTRUCT(Blueprintable)
struct FCombinedBodyPartInfo
{
	GENERATED_BODY()

	// 自定义部位命名，主要用来做一个标记 Use this variable to identify parts. This will not affect the process so use the name you want(eg "Left Hand")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombinationPartInfo")
	FName CustomBodyPartName;

	// 哪些骨骼名称进行组合, socket of skeleton asset (eg: "hand_l")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombinationPartInfo")
	TArray<FName> CombinedSocketNames;

	// 部位伤害相关信息 BodyPartHitInfo，组合部位中如果DamageMultip\HitMultip\ArmorLevel<0时，则默认用单独部位中的配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombinationPartInfo")
	FBodyPartHitInfo HitInfo;

	/** 是否参与被动技能「部位血量阈值触发」；开启后该部位血量低于下方百分比时可触发被动 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombinationPartInfo|PassiveThreshold")
	bool bEnablePassiveThreshold = false;

	/** 被动触发阈值：该部位剩余血量百分比低于此值时触发（0~100），仅当启用被动血量阈值时有效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombinationPartInfo|PassiveThreshold", meta = (EditCondition = "bEnablePassiveThreshold", EditConditionHides = true, ClampMin = "0", ClampMax = "100", UIMin = "0", UIMax = "100"))
	float PassiveThresholdPercent = 30.f;
};


// 受击动画四方向
UENUM(BlueprintType)
enum class EHitAnimDirection : uint8
{
	Default = 0	UMETA(DisplayName = "默认"),
	Front	    UMETA(DisplayName = "前"),
	Back	    UMETA(DisplayName = "后"),
	Left	    UMETA(DisplayName = "左"),
	Right	    UMETA(DisplayName = "右"),
};


// 伤害源类型
UENUM(BlueprintType)
enum class EDamageType : uint8
{
	PointDamage          UMETA(DisplayName = "点伤害"),
	SmallAoeDamage       UMETA(DisplayName = "小范围伤害"),
	DamageOverTime       UMETA(DisplayName = "持续伤害"),
	LargeAoeDamageInner  UMETA(DisplayName = "大范围伤害-内圈"),
	LargeAoeDamageOuter  UMETA(DisplayName = "大范围伤害-外圈")
};


// Damage元素属性，便于开发对应的特殊效果
UENUM(BlueprintType)
enum class EDamageElementType : uint8
{
	Default        UMETA(DisplayName = "默认"),
	Physical       UMETA(DisplayName = "物理"),
	Explosive      UMETA(DisplayName = "爆炸"), 
	Fire           UMETA(DisplayName = "火焰"),
	Ice            UMETA(DisplayName = "冰冻"),
	Poison         UMETA(DisplayName = "毒液"),
	Lightning      UMETA(DisplayName = "闪电")
};


// Damage计算方式
UENUM(BlueprintType)
enum class EDamageCalculationMethod: uint8
{
	// 按部位伤害计算 [有部位受击效果，以及对总体的伤害值]
	BodyPartBased        UMETA(DisplayName = "Body Part Based"),

	// 按总体伤害计算
	Overall              UMETA(DisplayName = "Overall"),

	// 先计算总体伤害，再计算部位伤害 [后续部位伤害的计算，只做部位受击效果，不会再反向传导给总体]
	OverallThenBodyPart  UMETA(DisplayName = "Overall Then Body Part")
};

// 骨骼部位类型
UENUM(BlueprintType)
enum class ENeonBodyPartType : uint8
{
	Normal = 0           UMETA(DisplayName = "普通部位"), // 没有任何特殊标记(如弱点、可断肢、可破坏等)的部位
	Dismember            UMETA(DisplayName = "可断肢的部位"),
	Destroy              UMETA(DisplayName = "可摧毁的部位"),
	ArmorBroken          UMETA(DisplayName = "可破甲的部位"),
	WeakPoint            UMETA(DisplayName = "弱点部位"),
};

// 怪物伤害类型Tag和对应的反应，便于后续策划快速配置想要的效果
USTRUCT(BlueprintType)
struct FDamageTypeWithReaction
{
	GENERATED_BODY()

	// 伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	FGameplayTag DamageTypeTag;

	// 伤害类型，按点伤害还是范围伤害计算
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	ENeonDamageType DamageType;

	// 伤害计算方式：
	// BodyPartBased：会先进行部位伤害计算，然后根据下面相关配置做相关部位受击表现，伤害血量最终也会作用到本体
	// Overall：直接对本体造成伤害，无需做部位伤害计算和相关的部位受击表现
	// OverallThenBodyPart：先直接对本体进行伤害计算，如果未死亡、或者死亡并没有特殊死亡效果，则会转入部位伤害计算，并根据下面配置做相关部位受击表现，伤害血量不会再反向作用回本体
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DamageTypeWithReaction")
	EDamageCalculationMethod DamageCalculationMethod = EDamageCalculationMethod::BodyPartBased;

	// 范围伤害情况下，只考虑对哪些部位类型的伤害计算 [如果没配置，则默认所有类型部位都考虑]
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DamageTypeWithReaction", meta = (EditCondition = "DamageType==ENeonDamageType.RadialDamage", EditConditionHides = true))
	TArray<ENeonBodyPartType> SupportedBodyPartTypesInRadialDamage;

	// 对敌人造成伤害时是否触发断肢效果 [只有怪物才有此表现]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool bEnableBodypartDismembered = false;

	// 肢体部位能否破坏, 破坏和断肢不一样，没有肢体飞出，被破坏的部位会隐藏或者进行材质替换  [只有怪物才有此表现]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool bEnableBodypartDestroyed = false;

	// 是否触发特殊死亡特效效果，触发时会隐藏怪物本地、播放一个特殊特效  [只有怪物才有此表现]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool bEnableSpecialDeathEffects = false;

	// 特殊死亡特效类型 [爆炸死亡 or 电击死亡]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction", meta = (EditCondition = "bEnableSpecialDeathEffects", EditConditionHides = true))
	EHitReactionEffectType SpecialDeathEffectType = EHitReactionEffectType::DeathExplode;

	// 是否触发动画受击反馈 [只有怪物才有此表现]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool bEnableHitAnimReaction = false;

	// 支持的受击动画反馈等级 [只有怪物才有此表现]，如果为空则默认所有等级都支持，如果不为空则只触发列表制定等级的动画反馈等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction", meta = (EditCondition = "bEnableHitAnimReaction", EditConditionHides = true))
	TArray<FString> EnableHitAnimReactionLevels;

	// 元素伤害类型 [预留：功能还未实现]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	EDamageElementType DamageElementType = EDamageElementType::Default;

	// 是否无视阵营和体型限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool IgnoreTeamOrSizeLimit = false;
	
	// 是否触发冲量受击反馈，【根据最新需求，取消怪物活着时候的受击冲量反馈】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction")
	bool bEnableImpulseReaction = false;

	// 支持的冲量反馈等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DamageTypeWithReaction", meta = (EditCondition = "!bEnableImpulseReaction", EditConditionHides = true))
	TArray<FString> EnableImpulseReactionLevels;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FGameplayTag& TargetDamageTypeTag) const
	{
		return TargetDamageTypeTag.IsValid() && TargetDamageTypeTag == DamageTypeTag;
	}

	FString ToString() const;
};

// 对应的动画信息
USTRUCT(BlueprintType)
struct FHitReactionAnimInfo
{
	GENERATED_BODY()

	// 要播放的动画资源，支持配置多个，并进行随机播放 【随机规则：第一次随机，第二次在上一次没播的受击动作中随机】
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UAnimMontage>> HitAnims;

	// 动画播放速率
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PlayRate = 1.f;
	
	// 动画播放的Section信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName StartSectionName = NAME_None;

	// 是否在服务器端也执行 [如果没有根位移，不需要在服务器端执行]
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool IsServerInclude = true;
};

// 区分肢体部位的受击反馈动画
USTRUCT(BlueprintType)
struct FHitReactionAnim
{
	GENERATED_BODY()

	// 受击动画对应的骨骼名，注意留一个默认的，用来处理全局受击动画
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionAnim")
	FName SocketName = FName("Default");

	// 不同方向的受击反馈动画
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionAnim")
	TMap<EHitAnimDirection, FHitReactionAnimInfo> DirectionAnims;
public:
	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InSocketName) const
	{
		return !InSocketName.IsNone() && InSocketName == SocketName;
	}

	EHitAnimDirection GetProperHitDirection(EHitAnimDirection Direction) const 
	{
		const FHitReactionAnimInfo* pReactionAnimInfo = DirectionAnims.Find(Direction);
		if(pReactionAnimInfo && pReactionAnimInfo->HitAnims.Num() > 0) // 确认有配置当前方向的受击动画资源
			return Direction;
		return EHitAnimDirection::Default;
	}
};


//USTRUCT for Hit feedback 受击反馈条件参数
USTRUCT(Blueprintable)
struct FHitFeedbackInfo
{
	GENERATED_BODY()

	// 角色当前所处的行为状态标记，支持多个状态配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	FGameplayTagContainer CharacterBehaviorTags;
	
	// 受击等级, such as: 1, 2-1, 2-2, 3
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	FString HitLevel;

	// 触发该等级受击动画所需达到的累积冲量值（注意这个是冲量 [HitVal] 而不是伤害数值）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	float HitValueThreshold = 0.0f;

	// 累积冲量值的统计时间范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	float HitTimeThreshold = 0.0f;

	// 触发受击后，再次触发的冷却时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	float CDTime = 0.0f;

	// 当前受击等级下是否同时触发冲量反馈
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	//bool bTriggerImpulseFeedback = true;

	//当前受击反馈是否可被高优先级反馈覆盖, true表示可被覆盖
	//示例: 高优先级受击反馈触发后, 当前较低优先级的反馈不再执行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	bool bCanBeOverridden = true;

	//[Montage] 受击反馈动画配置，可以区分肢体部位、配置默认、四方向受击反馈动画，注意留一个SocketName = FName("Default")，作为默认值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	TArray<FHitReactionAnim> HitReactionAnims;

	//[Montage] 区分肢体部位的受击反馈动画与冲量反馈区间阈值, key=BoneName
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	//TMap<FName, FHitReactionAnim> BodypartHitAnim;

	/**
	 * 受击累计值随时间衰减曲线
	 * 最终判定值 = 累积伤害值 + DecayCurve的Y值的积分值（等于面积） ？>= 阈值 ->触发受击动画
	 */ 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitFeedback")
	FRuntimeFloatCurve DecayCurve;

	// 特定移动状态下不触发相应受击反馈
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (Categories = "HitFeedback"))
	TArray<TEnumAsByte<EMovementMode>> TargetBlockedMovementModes;

	// 特定受伤状态下不触发相应的受击反馈
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (Categories = "HitFeedback"))
	TArray<ENeonAILimbInjuredAnimState> TargetBlockedInjuredAnimStates;

	// 当前移动模式下是否停止此受击反馈
	bool IsBlockedMovementMode(EMovementMode MovementMode)
	{
		return TargetBlockedMovementModes.Contains(MovementMode);
	}

	// 当前受击动画状态下是否停止此受击反馈
	bool IsBlockedInjuredAnimState(ENeonAILimbInjuredAnimState InjuredAnimState)
	{
		return TargetBlockedInjuredAnimStates.Contains(InjuredAnimState);
	}

	// 受击等级比较函数
	// AHitLevel>BHitLevel,  return true
	// AHitLevel<=BHitLevel, return false
	static bool CompareByHitLevel(const FString& AHitLevel, const FString& BHitLevel)
	{
		TArray<FString> AParts;
		AHitLevel.ParseIntoArray(AParts, TEXT("-"), true);
		TArray<FString> BParts;
		BHitLevel.ParseIntoArray(BParts, TEXT("-"), true);
		for (int32 i = 0; i < FMath::Max(AParts.Num(), BParts.Num()); ++i)
		{
			int32 AValue = (i < AParts.Num()) ? FCString::Atoi(*AParts[i]) : 0; // 没有更多部分, 视为0 
			int32 BValue = (i < BParts.Num()) ? FCString::Atoi(*BParts[i]) : 0;
			if (AValue != BValue)
			{
				return AValue > BValue; //降序 
			}
		}
		return false;
	}

	// 定义比较函数
	static bool CompareByHitParams(const FHitFeedbackInfo& AParam, const FHitFeedbackInfo& BParam)
	{
		return CompareByHitLevel(AParam.HitLevel, BParam.HitLevel); // 如果完全相等，返回 false
	}

	// FindByKey/IndexOfByKey 便于在TArray查找
	//inline bool operator==(const FString& InHitLevel) const
	//{
	//	return !InHitLevel.IsEmpty() && InHitLevel == HitLevel;
	//}

	/// <summary>
	/// 获取合适的受击动画索引，如果没有指定骨骼的，则尝试查找默认配置的
	/// </summary>
	int GetProperAnimBoneIndex(const FName& SocketName) const
	{
		int DefaultIndex = -1;
		for (int Index = 0; Index < HitReactionAnims.Num(); ++Index)
		{
			if (HitReactionAnims[Index].SocketName == SocketName)
			{
				return Index;
			}

			if (HitReactionAnims[Index].SocketName == FName("Default"))
			{
				DefaultIndex = Index;
			}
		}
		return DefaultIndex;
	}
	
};


//USTRUCT 冲量反馈配置参数
USTRUCT(Blueprintable)
struct FImpulseFeedbackInfo
{
	GENERATED_BODY()

	// 骨骼名称,部位配置需严格与骨骼体名称保持一致例如"hand_l". 全身配置字段命名为Global
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ImpulseFeedback")
	FName SocketName;

	// 冲量耐受上限 Normal impulse tolerance limit of this bodypart. eg: 100.0
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ImpulseFeedback")
	float ImpulseToleranceLimit = 100.f;

	// 冲量作用影响时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ImpulseFeedback")
	float ImpulseImpactTime = 0.1f;

	// 冲量反馈区间阈值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ImpulseFeedback")
	FRuntimeFloatCurve ImpulseThreshold;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InSocketName) const
	{
		return !InSocketName.IsNone() && InSocketName == SocketName;
	}

	FImpulseFeedbackInfo()
	{
	}
public:
	/**获取当前受击冲量对应的相应值,在函数内部计算DiffImpulse*/
	float GetFeedbackImpulse(float HitImpulse) const
	{
		const FRichCurve* Curve = ImpulseThreshold.GetRichCurveConst();
		if (Curve == nullptr || Curve->Keys.Num() == 0)
		{//未配置的情况下, 默认返回200
			return 200.0f;
		}
		float DiffImpulse = HitImpulse - ImpulseToleranceLimit;
		return Curve->Eval(DiffImpulse);
	}
};


//USTRUCT 死亡后的受击冲量反馈信息
USTRUCT(Blueprintable)
struct FDeathHitResponseInfo
{
	GENERATED_BODY()

	// 是否开启对尸体攻击时有攻击冲量反弹的效果，比如尸体或者断肢在地上，希望打击时能有跳起的效果，一般就需要开启此选项。【范围伤害不处理反弹】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse")
	bool bCanBounce = true;

	// 死亡后继续打击尸体时的默认附加冲量大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse")
	float DefaultAdditiveImpulse = 0.0f;

	// 【开启反弹条件下】，死亡后继续打击尸体时，无障碍物情况下的默认附加冲量大小 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse", meta = (EditCondition = "bCanBounce", EditConditionHides = true))
	float AdditiveImpulseWithoutObstacle = 0.0f;

	// 【开启反弹条件下】，死亡后继续打击尸体时，有障碍物情况下的默认附加冲量大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse", meta = (EditCondition = "bCanBounce", EditConditionHides = true))
	float AdditionalImpulseWithObstacle = 300.0f;

	//【开启反弹条件下】， 判断尸体后面是否有障碍物的检测距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse|Advanced", meta = (EditCondition = "bCanBounce", EditConditionHides = true))
	float TraceDistanceForObstacleCheck = 100.0f;

	// 【开启反弹条件下】，用球形探测的时候球形半径大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse|Advanced", meta = (EditCondition = "bCanBounce", EditConditionHides = true))
	float SphereRadiusForObstacleCheck = 25.0f;

	// 【开启反弹条件下】，判断后面障碍物的时候用的碰撞通道
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse|Advanced", meta = (EditCondition = "bCanBounce", EditConditionHides = true))
	TArray<TEnumAsByte<ECollisionChannel>> CollisionChannelsForObstacleCheck;

	// 死亡后每次受击，多长时间后关闭物理模拟
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathHitResponse")
	float DisablePhysicsTime = 10.0f;
};

// 简单Morph信息
USTRUCT(BlueprintType)
struct FMorphSimpleInfo
{
	GENERATED_BODY()

	// 对应的Morph目标名
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName TargetMorphName;

	// Morph目标变化时目标权重[默认是1，为了便于策划自己调效果，这里加一个可自定义的权重]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", UIMin = "0.0", ClampMax = "1.0", UIMax = "1.0"))
	float TargetMorphWeight = 1.0f;
};

// 对应的部位Morph受击信息
USTRUCT(BlueprintType)
struct FMorphFeedbackInfo
{
	GENERATED_BODY()

	// 支持多个Morph作为一个整体配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FMorphSimpleInfo> MorphSimpleInfos;

	// 支持同时配置多个材质ID变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FMaterialMaskSimpleInfo> MaterialMaskSimpleInfos;

	// Morph目标对应的骨骼名，1->多
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> TargetSocketNames;
};

// 爆炸物伤害受击反馈信息
USTRUCT(BlueprintType)
struct FExplosiveDamageFeedback
{
	GENERATED_BODY()

	// 支持的伤害源类型，只对某些伤害源做爆炸受击反馈处理
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback")
	TArray<ENeonDamageCauserType> SupportedDamageCauserTypes;

	// 是否启用贴花方案 【记住要在HitReactionDecalInfos配置的地方加上爆炸物贴花】
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback")
	//bool UseDecal = false;

	// 贴花检测的骨骼列表 [会先随机，然后往这几个骨骼打射线检测，如果命中的骨骼部位在检测列表中，则附加贴花]，如果未配置列表，则默认用部位配置中的所有骨骼
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|Decal", meta = (EditCondition = "UseDecal", EditConditionHides = true))
	//TArray<FName> DecalDetectionSockets;

	// 限制每次最多对多少个骨骼进行附加贴花
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|Decal", meta = (EditCondition = "UseDecal", EditConditionHides = true, ClampMin = "0", UIMin = "0", ClampMax = "6", UIMax = "6"))
	//int32 DecalSocketNumLimit = 1;

	// 存放Morph对象名和对应的多个骨骼名【Morph方案，代替贴花方案】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|Morph", meta = (EditCondition = "!UseDecal", EditConditionHides = true))
	TArray<FMorphFeedbackInfo> MorphFeedbackInfos;

	// 限制每次最多对多少个MorphTarget进行变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|Morph", meta = (EditCondition = "!UseDecal", EditConditionHides = true, ClampMin = "0", UIMin = "0", ClampMax = "12", UIMax = "12"))
	int32 MorphTargetNumLimit = 5;

	// 材质中的爆炸参数标识，开启了此参数才会启用对应的MaskID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|Material", meta = (EditCondition = "!UseDecal", EditConditionHides = true))
	FName ExplosionParameterIdentification = FName("ProgressID_01");

	// 射线检测总次数限制【由于贴花和Morph方案都需要射线检测，这里进行一个总次数限制，避免性能太低】
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|RayTrace", meta = (ClampMin = "0", UIMin = "0", ClampMax = "30", UIMax = "30"))
	//int32 RayTraceNumLimit = 10;

	// 射线检测时，当击中的目标骨骼和当前检测骨骼不一致时，通过一定范围阈值判断是否算击中
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ExplosiveDamageFeedback|RayTrace")
	//float HitDistanceErrorThreshold = 20.0f;
};

// 受击动画播放信息
USTRUCT(BlueprintType)
struct FHitAnimPlayedInfo
{
	GENERATED_BODY()

	// 当前受击值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 HitLevel;

	FHitAnimPlayedInfo()
	: HitLevel(0) 
	{}

	FHitAnimPlayedInfo(int32 InHitLevel)
		: HitLevel(InHitLevel) {}
};


//USTRUCT 部位默认配置
USTRUCT(Blueprintable)
struct FBodyPartGlobalDefaultInfo
{
	GENERATED_BODY()

	// 默认伤害倍率系数，找不到对应部位的伤害系数时会用这个 eg: "1.0"->100%, "1.2->120%", "0"=Invulnerable*/
	//UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	//float DefaultDamageMultiplier = 1.0f;

	// 默认对部位血量的伤害倍率系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	float DefaultPartDamageMultip = 1.f;

	// 默认对主体血量的伤害倍率系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	float DefaultMainDamageMultip = 1.f;

	// 默认受击倍率系数 仅作用于受击动画反馈，找不到对应部位的伤害系数时会用这个
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	float DefaultHitMultiplier = 1.0f;

	// 默认扛爆炸伤害系数 [接收爆炸伤害=（1-扛爆炸伤害系数）*爆炸物伤害] 
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BodyPartHitInfo", meta = (ClampMin = "0", UIMin = "0", ClampMax = "1", UIMax = "1"))
	//float ExplosionResistanceFactor = 0.0f;

	// 默认扛爆炸伤害系数 [接收爆炸伤害=（1-扛爆炸伤害系数）*爆炸物伤害] 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo", meta = (ClampMin = "0", UIMin = "0", ClampMax = "1", UIMax = "1"))
	float DefaultExplosionResistanceFactor = 0.0f;

	// 默认护甲等级 The defense level of Armor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo", meta = (ClampMin = "0", UIMin = "0"))
	int32 DefaultArmorLevel = 0;

	// 默认的受击相关特效
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	FHitReactionEffects DefaultHitEffects;

	// 是否开启特殊死亡特效，死亡时销毁角色，播特定特效
	UPROPERTY(EditAnywhere, Category = "GlobalDefaultInfo")
	bool bEnableSpecialDeathEffect = false;

	// 受击的时候抛出Message事件 [Gameplay Message SubSystem事件]，如果Tag为空则不抛出
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo")
	FGameplayTag GameplayMessageTagForHit;

	// 限制范围伤害时，最多对多少个部位造成伤害
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo", meta = (ClampMin = "1", UIMin = "1", ClampMax = "16", UIMax = "16"))
	int MaxDamagedPartsInRadialDamage = 5;

	// Mask材质中的爆炸参数标识，开启了此参数才会启用对应的MaskID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GlobalDefaultInfo|Material")
	FName MaterialMaskParameterIdentification = FName("ProgressID_01");
};

//USTRUCT AI尸体管理器配置信息
USTRUCT(Blueprintable)
struct FCorpseManagerInfo
{
	GENERATED_BODY()

	/**
	 * 是否启用AI尸体管理器
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corpse Manager", meta = (DisplayName = "Enable Corpse Manager"))
	bool bEnableCorpseManager = true;

	/**
	 * 最大尸体数量上限
	 * 当尸体数量超过此值时，会自动清理最远的尸体
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corpse Manager", meta = (DisplayName = "Max Corpse Count", ClampMin = "0"))
	int32 MaxCorpseCount = 50;

	/**
	 * 距离阈值（单位：厘米）
	 * 当两个尸体距离玩家位置相差小于此值时，视为相同距离，将按时间清理更老的尸体
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corpse Manager", meta = (DisplayName = "Distance Threshold (cm)", ClampMin = "0"))
	float DistanceThreshold = 1000.0f;
};

//USTRUCT 相机后处理
USTRUCT(Blueprintable)
struct FCameraPostProcessHitInfo
{
	GENERATED_BODY()

	// 当玩家距离怪物多远攻击时，击中的血液溅射到相机屏幕上
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CameraPostProcess")
	float MonsterBeHitDistance = 300.0f;

	// 相机后处理Tag for怪物被攻击
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CameraPostProcess")
	FGameplayTag CameraPostProcessTagForMonsterBeHit;

	// 玩家受击时相机后处理Tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CameraPostProcess")
	FGameplayTag CameraPostProcessTagForPlayerBeHit;

	// 玩家掉落受伤时相机后处理Tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CameraPostProcess")
	FGameplayTag CameraPostProcessTagForPlayerFallD;
};


// 定义死亡的时候Ragdoll方式
UENUM(BlueprintType)
enum class EDeathRagdollDirectionType : uint8
{
	VelocityDirection				   UMETA(DisplayName = "当前帧速度方向"),
	HitDirection					   UMETA(DisplayName = "受击方向"),
};

/**
 * @brief 死亡溶解效果配置
 * 
 * 【设计思路】
 * 将死亡溶解相关的所有配置参数集中管理，便于代码维护和扩展。
 * 
 * 【功能说明】
 * - bEnableDissolveEffect: 是否启用死亡溶解效果
 * - DissolveDistance: 溶解距离（单位：厘米）
 * - DissolveStartDelay: 溶解开始延迟（秒）
 * - bDissolveOnAnimationEnd: 是否在动画结束后才开始溶解
 * - DissolveDelayWhenNoAnim: 未找到死亡动画时的溶解延迟（秒）
 *
 * 【计算公式】
 * - DissolveDuration = DissolveDistance / DissolveSpeed（DissolveSpeed 来自 UNeonHitSettings 全局配置）
 * 【常量说明】
 * - DISSOLVE_MIN_VALUE: 溶解参数最小值（初始值，完全不溶解时的值，固定为 0.0）
 * - DISSOLVE_MAX_VALUE: 溶解参数最大值（完全溶解时的值，固定为 1.0）
 * - DISSOLVE_PARAMETER_NAME: 材质参数名（固定为 "DeathFadeOut"）
 * - FADE_DISTANCE_PARAMETER_NAME: 材质参数名（固定为 "FadeDistance"）
 */
USTRUCT(BlueprintType)
struct FDeathDissolveInfo
{
	GENERATED_BODY()

	// 是否启用死亡溶解效果
	// 【注意】当此参数开启时，死亡倒计时将根据溶解配置动态计算：
	//   - 如果 bDissolveOnAnimationEnd 为 false：死亡倒计时 = 溶解时长
	//   - 如果 bDissolveOnAnimationEnd 为 true：死亡倒计时 = 动画时长 + 溶解时长 + MainBodyDelayDestoryTime（额外延迟）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve")
	bool bEnableDissolveEffect = true;

	// 溶解距离（单位：厘米）
	// 【说明】怪物完全溶解入地需要移动的距离
	// 【配置方式】
	//   - 手动配置：设置此值为正数（> 0），使用配置值
	//   - 自动计算：设置此值为 0 或负数，基于 Actor Bounds 自动计算（已暂时禁用）
	// 【计算公式】DissolveDuration = DissolveDistance / DissolveSpeed
	// 【示例】大型怪物可配置 300，小型怪物可配置 100，设置为 0 则自动计算
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve", meta = (EditCondition = "bEnableDissolveEffect"))
	float DissolveDistance = 150.0f;

	// 溶解开始延迟（秒）- 死亡后延迟多久开始溶解
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve", meta = (EditCondition = "bEnableDissolveEffect"))
	float DissolveStartDelay = 0.0f;

	// 是否在动画结束后才开始溶解（如果为true，则等待死亡动画播放完成后再开始溶解）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve", meta = (EditCondition = "bEnableDissolveEffect"))
	bool bDissolveOnAnimationEnd = true;

	// 未找到死亡动画时的溶解延迟（秒）- 如果未找到合适的死亡动画，延迟指定时间后直接播放溶解效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve", meta = (EditCondition = "bEnableDissolveEffect"))
	float DissolveDelayWhenNoAnim = 5.0f;
};

//USTRUCT 怪物死亡的那一帧，死亡和Ragdoll配置
USTRUCT(Blueprintable)
struct FDeathRagdollInfo
{
	GENERATED_BODY()

	// 要播放的死亡动画资源
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll", meta=(EditCondition="!bUseConditionDeathMontage", EditConditionHides))
	TArray<TObjectPtr<UAnimMontage>> DeathAnims;

	// 条件死亡动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll", meta=(EditCondition="bUseConditionDeathMontage", EditConditionHides))
	TArray<FNeonAIConditionMontageConfig> DeathConditionAnims;

	// TODO: 将相关实现移至ChooserTable中
	// 临时逻辑解决不同姿态下的死亡动画播放问题
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	bool bUseConditionDeathMontage = false;

	// 死亡动画播放速率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathRagdoll")
	float PlayRate = 1.f;

	// AK音效资源 for death
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	TObjectPtr<UAkAudioEvent> AkEventForDeath;

	// 当速度大于多少的时候，才播放ragdoll，否则播放动画；如果未配置死亡动画，则直接播放ragdoll
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	float RagdollSpeedThreshold = 100.0f;

	// 施加死亡冲量时默认施加到的骨骼 【如果没有配置则默认用根骨骼】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	FName ImpulseSocketName = NAME_None;

	//bVelChange If true, Strength（强度值）被视为速度的变化量而非冲量（即质量不会产生影响）.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	bool ImpulseChangeVelocity = false;

	// 要替换的碰撞预设名
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	FName CollisionProfileName = FName("BrokenBodyMesh");

	// 施加冲量时使用速度方向还是受击方向
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	EDeathRagdollDirectionType RagdollDirection = EDeathRagdollDirectionType::VelocityDirection;

	// Ragdoll的时候，对应的冲量叠加值，【最终冲量=枪的冲量大小+叠加冲量】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	float ImpulseOverlayValue = 0.f;

	// 动画中的Ragdoll通知,【需和动画中配置的一致】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	FName RagdollEventNameInAnim = FName("ToRagdoll");

	// 死亡后缓存的动画姿态名
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	FName PoseSnapshotName = FName("RagdollDeathPose");

	// 怪物主尸体延迟多久后消失
	// 【注意】当 bEnableDissolveEffect 开启时：
	//   - 如果 bDissolveOnAnimationEnd 为 false：此参数失效，死亡倒计时 = 溶解时长
	//   - 如果 bDissolveOnAnimationEnd 为 true：此参数作为额外延迟时间，死亡倒计时 = 动画时长 + 溶解时长 + MainBodyDelayDestoryTime
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	float MainBodyDelayDestoryTime = 30.0f;

	// 是否生成替身，用简化替身代替本体 【注意：开启此选项时必须确保有配置断肢动画蓝图】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll")
	bool bShouldSpawnDoppelganger = false;

	// 是否要在蓝图中重载 【谨慎选择！！如果勾选，死亡时在代码中不做处理，需根据发送的相关事件，在蓝图中自行处理】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll|Advanced")
	bool bOverrideNativeRadgollProcess = false;

	// 是否要开启连续碰撞检测，【主要为了防止Ragdoll的时候穿透墙壁】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll|Advanced")
	bool bEnableContinuousCollisionDetection = false;

	// 开启连续碰撞检测时，多长时间后自动关闭 【避免性能开销太大】
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll|Advanced", meta = (EditCondition = "bEnableContinuousCollisionDetection", EditConditionHides = true))
	float DisableContinuousCollisionDetectionTime = 0.1f;

	// Server端延迟多久后自动销毁，需预留可RPC到客户端的时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DeathRagdoll|Advanced")
	float ServerDelayDestoryTime = 0.5f;

	// 进入到Ragdoll后，多长时间后关闭物理模拟
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathRagdoll")
	float DisablePhysicsTime = 15.0f;

	// 死亡溶解效果配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DeathRagdoll")
	FDeathDissolveInfo DissolveInfo;
};

// 受击音效配置
USTRUCT(Blueprintable)
struct FHitSoundEffectCofing
{
	GENERATED_BODY()

	// 配置触发音效的剩余血量百分比 (从低到高排序，如0.2, 0.4, 0.6, 0.8)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TArray<float> TriggerHitHealthPercentages;

	// AK音效资源 for Hit
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> HitAkEvent;

	// 音效冷却时间(秒)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0.0"))
	float SoundCooldown = 0.5f;
};

// 受击音效信息
USTRUCT(Blueprintable)
struct FHitSoundEffectRuntimeInfo
{
	GENERATED_BODY()

	// 配置触发音效的剩余血量百分比 (从低到高排序，如0.2, 0.4, 0.6, 0.8)
	UPROPERTY(BlueprintReadWrite, Category = "Sound")
	TArray<float> TriggerHitHealthPercentages;

	// 记录哪些百分比点已经触发过
	UPROPERTY(BlueprintReadWrite, Category = "Sound")
	TArray<bool> ProcessedPercentages;

	// 记录上次播放音效的时间
	UPROPERTY(BlueprintReadWrite, Category = "Sound")
	float LastSoundPlayTime = 0.0f;

	// 初始化
	void Init(const FHitSoundEffectCofing& HitSoundEffectCofing);

	void CheckAndPlayHitSound(const FHitSoundEffectCofing& HitSoundEffectCofing, float CurrentHealthPercent, float CurrentTime, AActor* Owner);

	// 重置已有的记录，便于和回收池匹配上
	void Reset();
};

// 爆炸导致的Morph变化信息
USTRUCT(Blueprintable)
struct FExplosiveMorphRuntimeInfo
{
	GENERATED_BODY()

	// 目标Morph对象名
	UPROPERTY(BlueprintReadWrite, Category = "MorphInfo")
	int MorphFeedbackInfoIndex = 0;

	// 是否已经修改到目标值
	UPROPERTY(BlueprintReadWrite, Category = "MorphInfo")
	bool IsWeightChanged = false;
};

// 受击音效信息
USTRUCT(Blueprintable)
struct FExplosiveFeedbackRuntimeInfo
{
	GENERATED_BODY()

	// 可修改参数的材质实例指针 【旧方案】
	UPROPERTY(BlueprintReadWrite, Category = "ExplosiveFeedback")
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ExplosiveMaterials;

	// 爆炸导致的Morph变化信息
	UPROPERTY(BlueprintReadWrite, Category = "ExplosiveFeedback")
	TArray<FExplosiveMorphRuntimeInfo> ExplosiveMorphInfos;
};

// HitReactionData 
UCLASS()
class UHitReactionDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	void ValidateBodyPartNames();
#endif

	// 是否开启分部位伤害计算逻辑
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitReactionData")
	bool bEnableBodypartDamage = true;

	// 找不到对应的部位配置时，将使用全局默认配置里面的参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData")
	FBodyPartGlobalDefaultInfo GlobalDefaultInfo;

	// 单独部位配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData", meta = (EditCondition = "bEnableBodypartDamage", EditConditionHides = true))
	TArray<FBodyPartInfo> SeparateBodyParts;

	// 组合部位配置 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData", meta = (EditCondition = "bEnableBodypartDamage", EditConditionHides = true))
	TArray<FCombinedBodyPartInfo> CombinationBodyParts;

	// 对应的断肢Class，如果没有断肢功能无需配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Dismember", meta = (EditCondition = "bEnableBodypartDamage", EditConditionHides = true))
	TSubclassOf<class ANeonDismemberPart> DismemberPartClass;

	// 对应的断肢动画蓝图，如果没有则可能断肢生成的位置和实际断肢位置对应不上
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Dismember", meta = (EditCondition = "bEnableBodypartDamage", EditConditionHides = true))
	TSubclassOf<class UNeonDismemberPartAnimInstance> DismemberPartAnimInstance;

	// 怪物对应的断肢受击冲量反馈配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Dismember", meta = (EditCondition = "bEnableDeathHitFeedback", EditConditionHides = true))
	FDeathHitResponseInfo LimbDeathHitResponse;

	// 断肢对应的材质相关配置信息 【只有新怪才需要】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Dismember")
	FReplaceDismemberPartInfo ReplaceDismemberPartInfo;

	// Enable hit animation feedback (typically for AI characters, not player characters)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|HitFeedback")
	bool bEnableHitFeedback = false;

	// Hit animation ChooserTable (CHT-based animation selection system)
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "HitReactionData|HitFeedback", meta = (DisplayName = "Hit Animation Chooser"))
	TObjectPtr<UChooserTable> HitAnimationChooser = nullptr;
	
	// Hit feedback configurations for different levels (legacy system, used when CHT is not configured)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|HitFeedback", meta = (EditCondition = "bEnableHitFeedback", EditConditionHides = true))
	TArray<FHitFeedbackInfo> HitFeedbackConfigs;

	// 是否开启受击冲量反馈，【按最新需求已经废弃此功能】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|ImpulseFeedback")
	bool bEnableImpulseFeedback = false;

	// 冲量反馈配置,区分肢体与全局. 全身配置字段命名为Global 【暂时未用到】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|ImpulseFeedback", meta = (EditCondition = "bEnableImpulseFeedback", EditConditionHides = true))
	TArray<FImpulseFeedbackInfo> ImpulseFeedbackConfigs;

	// 全局冲量对应的SocketName
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitReactionData|ImpulseFeedback", meta = (EditCondition = "bEnableImpulseFeedback", EditConditionHides = true))
	FName GlobalImpulseSocketName = FName("Global");

	// Enable death impulse feedback on corpse (typically for AI characters, not player characters)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Death")
	bool bEnableDeathHitFeedback = false;

	// Death animation ChooserTable (CHT-based death animation selection system)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Death")
	TObjectPtr<UChooserTable> DeathAnimationChooser = nullptr;

	// Death ragdoll configuration (parameters for ragdoll physics on death frame)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Death")
	FDeathRagdollInfo DeathRagdollInfo;

	// 怪物死亡后的主体受击冲量反馈配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Death", meta = (EditCondition = "bEnableDeathHitFeedback", EditConditionHides = true))
	FDeathHitResponseInfo MainBodyDeathHitResponse;

	// 相机后处理相关数据 【角色专属】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Camera")
	FCameraPostProcessHitInfo CameraPostProcessHitInfo;

	// 受击音效配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Sound")
	FHitSoundEffectCofing HitSoundEffectInfo;

	// 抗爆炸系数: Key: PawnStateTag, Value: 爆炸系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|State")
	TMap<FGameplayTag, float> StateExplosionResistanceFactors;

	// 是否开启爆炸受击表现
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Explosion")
	bool bEnableExplosiveDamageFeedback = true;

	// 爆炸物伤害反馈 - 贴花效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitReactionData|Explosion", meta = (EditCondition = "bEnableExplodeMorph", EditConditionHides = true))
	FExplosiveDamageFeedback ExplosiveDamageFeedback;

public:
	/** 若该部位启用了被动血量阈值触发，返回 true 并写出阈值百分比；否则返回 false */
	bool GetPassiveThresholdPercentForPart(FName BodyPartName, float& OutThresholdPercent) const;
};

// 骨骼伤害类型
UENUM(BlueprintType)
enum class ENeonDamageBoneType : uint8
{
	HitBone               UMETA(DisplayName = "受击骨骼"),
	DismemberedBone       UMETA(DisplayName = "断肢骨骼"),
	DestoriedBone         UMETA(DisplayName = "破坏骨骼"),
};

// 伤害信息的网络包体
USTRUCT(Blueprintable)
struct FRepDamageInfo
{
	GENERATED_BODY()

#pragma region Damage
protected:
	// 伤害类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	ENeonDamageType DamageType = ENeonDamageType::PointDamage;

	// 伤害来源类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	ENeonDamageCauserType DamageCauserType = ENeonDamageCauserType::Default;

	// DamageInstigator
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	TObjectPtr<AActor> DamageInstigator = nullptr;

	//DamageCauser
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	TObjectPtr<AActor> DamageCauser = nullptr;

	// 伤害源位置，便于计算攻击方向 【如果是点伤害武器则是射线检测起始点，如果是范围伤害武器是发送爆炸的位置】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	FVector DamageOrigin = FVector::ZeroVector;

	// 击中点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	FVector HitLocation = FVector::ZeroVector;

	// 击中的法线方向
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	FVector ImpactNormal = FVector::ZeroVector;

	// 击中的骨骼 【如果是枪械点伤害，才有此字段】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	FName HitSocketName;

	// 冲量大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	float HitImpulse = 0.0f;

	// 受击值大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	float HitVal = 0.f;
	
	// 攻击等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	int32 AttackLevel = 0;

	// 实际伤害大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	float Damage = 0.0f;
	
	// 伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	FGameplayTag DamageTypeTag;

public:
	void SetDamageType(ENeonDamageType InDamageType);
	ENeonDamageType GetDamageType() const;
	void SetDamageCauserType(ENeonDamageCauserType InDamageCauserType);
	ENeonDamageCauserType GetDamageCauserType() const;
	void SetDamageInstigator(AActor* InDamageInstigator);
	AActor* GetDamageInstigator() const;
	void SetDamageCauser(AActor* InDamageCauser);
	AActor* GetDamageCauser() const;
	void SetDamageOrigin(const FVector& InDamageOrigin);
	const FVector& GetDamageOrigin() const;
	void SetHitLocation(const FVector& InHitLocation);
	const FVector& GetHitLocation() const;
	void SetImpactNormal(const FVector& InImpactNormal);
	const FVector& GetImpactNormal() const;
	void SetHitImpulse(float InHitImpulse);
	float GetHitImpulse() const;
	void SetAttackLevel(int32 InAttackLevel);
	int32 GetAttackLevel() const;
	void SetDamage(float InDamage);
	float GetDamage() const;
	void SetHitVal(float InHitVal);
	float GetHitVal() const;
	void SetDamageTypeTag(FGameplayTag InDamageTypeTag);
	FGameplayTag GetDamageTypeTag() const;

	void SetHitSocketName(const FName& SocketName);
	const FName& GetHitSocketName() const;
	
#pragma endregion

#pragma region Death
protected:
	// 伤害和死亡相关Flag 【第0位：是否已经处于死亡状态，第1位：是否致命伤害，第2位：是否触发特殊死亡效果，其他位未用到】
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	uint8 DamageFlags = 0;

	// 特殊死亡特效类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	EHitReactionEffectType SpecialDeathEffectType = EHitReactionEffectType::DeathExplode;

	//是否阻止通用死亡表现
	UPROPERTY()
	bool bBlockGeneralDeathAppearance = false;
	
public:
	void SetAlreadyDead(bool InIsAlreadyDead);
	bool IsAlreadyDead() const;
	void SetFatalDamage(bool InIsFatalDamage);
	bool IsFatalDamage() const;
	void SetTriggerSpecialDeathEffect(bool IsTrigger);
	bool IsTriggerSpecialDeathEffect() const;
	void SetBlockGeneralDeathAppearance(bool InIsBlockGeneralDeathAppearance);
	bool IsBlockGeneralDeathAppearance() const;
	void SetSpecialDeathEffectType(EHitReactionEffectType InSpecialDeathEffectType);
	EHitReactionEffectType GetSpecialDeathEffectType() const;
#pragma endregion

#pragma region BitOp
protected:
	// 设置数组索引位
	void SetBitIndex(int64& Storage, int32 BitIndex);

	// 清除位数组索引位
	void ClearBitIndex(int64& Storage, int32 BitIndex);

	// 检查骨骼索引位是否设置
	bool HasBitIndex(const int64& Storage, int32 BitIndex) const;
	
	// 获取所有设置的骨骼索引
	TArray<int32> GetBitIndexes(const int64& Storage) const;
#pragma endregion

#pragma region HitBone
protected:
	// 受伤的骨骼名列表，为了进行分部位伤害计算 todo 尽量不要超过64位
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	int64 HitBoneIndexs = 0;

	// 发生断肢的部位列表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	int64 DismemberedBoneIndexs = 0;

	// 发生破坏的部位列表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RepDamageInfo")
	int64 DestoriedBoneIndexs = 0;

public:
	// 设置某种类型的骨骼索引
	void SetBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex);

	// 清除某种类型的骨骼索引
	void ClearBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex);

	// 检查是否包含某种骨骼索引
	bool HasBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex) const;

	// 获取某种类型的骨骼索引
	TArray<int32> GetBoneIndexes(ENeonDamageBoneType DamageBoneType) const;

	// 设置断肢骨骼索引
	void SetDismemberedBoneIndex(uint32 BoneIndex);

	// 设置破坏骨骼索引
	void SetDestoriedBoneIndex(uint32 BoneIndex);
#pragma endregion

#pragma region HitAnim
protected:
	// 触发的受击动画索引信息 [0-3位对应受击方向，4-11位对应受击骨骼动画索引，12-15位对应受击等级的索引]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NetPointDamage")
	int32 HitAnimPack = -1;

	// 定义掩码和位移量
	int32 RANDOM_ANIM_INDEX_MASK = 0xF; //Random Anim Index 0-3位: 某个方向配置下的随机动画下标 (4 bits)
	int32 HITDIRECTION_MASK = 0xF0;     //HitDirection 4-7位: 受击方向 (4 bits)
	int32 HITBONE_INDEX_MASK = 0xF00;   //BoneIndex 8-11位: 骨骼下标索引 (4 bits)
	int32 HITLEVEL_MASK = 0xF000;       //HitLevel 12-15位: 受击等级 (4 bits)

	static const int32 RANDOM_ANIM_INDEX_SHIFT = 0; // 随机动画下标索引偏移量
	static const int32 HITDIRECTION_SHITF = 4;      // 受击方向索引偏移量
	static const int32 HITBONE_INDEX_SHIFT = 8;     // 受击骨骼索引偏移量
	static const int32 HITLEVEL_SHIFT = 12;         // 受击等级索引偏移量

public:
	// 从HitAnimPack中提取RandomAnimIndex
	int32 GetRandomAnimIndexFromAnimPack() const;

	// 从HitAnimPack中提取HitDirection
	EHitAnimDirection GetHitDirectionFromAnimPack() const;

	// 从HitAnimPack中提取BoneIndex
	int32 GetAnimBoneIndexFromAnimPack() const;

	// 从HitAnimPack中提取HitLevel
	int32 GetHitLevelFromAnimPack() const;

	// 组合各部分信息为HitAnimPack
	void MakeHitAnimPack(int32 RandomAnimIndex, EHitAnimDirection HitAnimDirection, int32 ReactionAnimBoneIndex, int32 HitLevel);

	static int32 MakeHitAnimPackImpl(int32 RandomAnimIndex, EHitAnimDirection HitAnimDirection, int32 ReactionAnimBoneIndex, int32 HitLevel);

	// 重置HitAnimPack
	void HitAnimPackReset();
	
	// HitAnimPack是否有效
	bool IsHitAnimPackValid() const;

	// 设置HitAnimPack
	void SetHitAnimPack(int32 InHitAnimPack);

	int32 GetHitAnimPack() const { return HitAnimPack; }
#pragma endregion

#pragma region CHTAnimInfo
protected:
	// CHT flag bits enum (avoid magic numbers)
	enum class ECHTFlagBit : uint8
	{
		HasNonDefaultPlayRate = 0,  // bit0: Has non-default PlayRate (!=1.0)
		ServerInclude = 1,           // bit1: Should execute on server
		// bit2-7: Reserved for future use
	};

	// CHT selected montage - NotReplicated, reconstructed on client Saves 8-16 bytes by not replicating AnimMontage
	UPROPERTY(NotReplicated)
	TObjectPtr<UAnimMontage> CHTSelectedMontage = nullptr;

	// HitReactionData reference for client CHT ;reconstruction Uses NetGUID caching 
	UPROPERTY()
	TObjectPtr<UHitReactionDataAsset> HitReactionDataRef = nullptr;

	/**Server evaluates CHT once to get result index, client uses index to get result directly from CookedResults*/ 
	UPROPERTY()
	int32 CHTResultIndex = 0;

	// Flag bits for conditional replication
	// Uses ECHTFlagBit enum for clarity
	UPROPERTY()
	uint8 CHTFlags = 0;

	/**Learned from VMM_Locomotion: Only meaningful when HasNonDefaultPlayRate=true
		Note: RPC serializes all UPROPERTY fields, still sends 4 bytes
		True conditional replication requires custom NetSerialize (future optimization)*/
	UPROPERTY()
	float CHTPlayRateValue = 1.0f;

public:
	// Set CHT data (called on server after CHT evaluation)
	// Learned from VMM_Locomotion: Sync result index instead of input parameters
	void SetCHTData(
		UHitReactionDataAsset* InHitReactionData,
		int32 InResultIndex,  // CHT output result index
		float InPlayRate,
		bool InServerInclude);
	
	// Set CHT montage for client (after client reconstruction)
	void SetCHTMontageForClient(UAnimMontage* InMontage);
	
	// CHT state query
	bool IsCHTMode() const { return HitReactionDataRef != nullptr; }
	UAnimMontage* GetCHTMontage() const { return CHTSelectedMontage; }
	float GetCHTPlayRate() const;
	bool IsCHTServerInclude() const;
	
	// CHT reconstruction data getters
	UHitReactionDataAsset* GetHitReactionDataRef() const { return HitReactionDataRef; }
	int32 GetCHTResultIndex() const { return CHTResultIndex; }
	
	// Reset CHT data
	void ResetCHTData();

private:
	// 位域操作辅助函数
	void SetCHTFlag(uint8 BitIndex, bool Value);
	bool GetCHTFlag(uint8 BitIndex) const;

public:
	FString GetInstigatorInfo() const;
	FString ToString() const;

#pragma endregion
};

//NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonHitReaction, Log, All);

UENUM()
enum class EBodyPartNetInfoDirtyFlag : uint8
{
	None = 0,
	HealthFlag = 1 << 0,
	DismemberedFlag = 1 << 1,
	DestoriedFlag = 1 << 2,
	ExplosionDamageStateFlag = 1 << 3,
	ArmorLevelFlag = 1 << 4,
};

/**
 * @brief 单个身体部位的运行时同步信息，作为 FastArray 的一个元素。
 */
USTRUCT(BlueprintType)
struct FBodyPartNetInfoEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	// 构造函数
	FBodyPartNetInfoEntry()
		: CurrentHealth(0.0f)
		, IsDismembered(false)
		, IsDestoried(false)
		, IsInExplosionDamageState(false)
		, ArmorLevel(0)
	{
	}

	// 当前部位的血量，某个部位有可能是组合部位，对应多个Socket
	UPROPERTY(BlueprintReadWrite)
	int32 CurrentHealth = 0;

	// 是否已经断肢
	UPROPERTY(BlueprintReadWrite)
	bool IsDismembered = false;

	// 是否已经部位破坏
	UPROPERTY(BlueprintReadWrite)
	bool IsDestoried = false;

	// 是否已经处于爆炸损伤状态
	UPROPERTY(BlueprintReadWrite)
	bool IsInExplosionDamageState = false;

	UPROPERTY(BlueprintReadWrite)
	int32 ArmorLevel = 0;

	// 如果添加UObject的同步，需在ReplicateSubobjects填写相关逻辑
};

/**
 * @brief 运行时主体状态相关同步信息
 */
USTRUCT(BlueprintType)
struct FMainPartNetInfo
{
	GENERATED_BODY()

	// 构造函数
	FMainPartNetInfo()
	{
	}

	// 主体血量
	//UPROPERTY(BlueprintReadWrite)
	//float CurrentHealth = 100.0f;
	
	// 是否已经死亡
	UPROPERTY(BlueprintReadWrite)
	bool IsDead = false;

	// 造成致命伤害时的DamageInstigator
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> DamageInstigator = nullptr;
	
	// 造成致命伤害时对应的Tag信息
	UPROPERTY(BlueprintReadWrite)
	FGameplayTag FatalDamageTag;

	// 造成致命伤害的冲量信息
	UPROPERTY(BlueprintReadWrite)
	float FatalDamageImpulse = 0.0f;

	// 造成致命伤害的受击方向信息  
	UPROPERTY(BlueprintReadWrite)
	FVector FatalDamageHitDirection = FVector::ZeroVector;

	// 造成致命伤害的受击骨骼信息，点伤害有，范围伤害没有
	UPROPERTY(BlueprintReadWrite)
	FName FatalDamageHitBone;

	// 造成致命伤害时服务器时间，用于后续做一些兜底逻辑
	UPROPERTY(BlueprintReadWrite)
	float FatalDamageServerTime = 0.0f;

	// 是否除非特殊死亡，这种状态下，客户端无需处理死亡表现，等回收池回收或者销毁
	UPROPERTY(BlueprintReadWrite)
	bool IsTriggerSpecialDeath = false;

	void Reset()
	{
		IsDead = false;
		DamageInstigator = nullptr;
		FatalDamageTag = FGameplayTag::EmptyTag;
		FatalDamageImpulse = 0.0f;
		FatalDamageHitDirection = FVector::ZeroVector;
		FatalDamageHitBone = FName("None");
		FatalDamageServerTime = 0.0f;
		IsTriggerSpecialDeath = false;
	}

	FString ToString()
	{
		FString InstigatorName;
		if(IsValid(DamageInstigator))
			InstigatorName = DamageInstigator->GetName();
		return FString::Printf(TEXT("IsDead %d,DamageInstigator %s,FatalDamageTag %s,FatalDamageImpulse %.2f,FatalDamageHitDirection %s,FatalDamageHitBone %s, FatalDamageServerTime:%.2f IsTriggerSpecialDeath:%d"),
			IsDead,
			*InstigatorName,
			*FatalDamageTag.ToString(),
			FatalDamageImpulse,
			*FatalDamageHitDirection.ToString(),
			*FatalDamageHitBone.ToString(),
			FatalDamageServerTime,
			IsTriggerSpecialDeath);
	}
};


/**
 * @brief 身体部位信息数组的序列化器。
 * 继承自 FFastArraySerializer，用于管理和高效同步 FBodyPartNetInfoEntry 数组。
 */
USTRUCT(BlueprintType)
struct FBodyPartNetInfoList : public FFastArraySerializer
{
	GENERATED_BODY()

	FBodyPartNetInfoList()
		: OwnerHitComponent(nullptr)
	{
	}

	FBodyPartNetInfoList(UHitReactionComponent* InOwnerComponent)
		: OwnerHitComponent(InOwnerComponent)
	{
	}
public:
	//~FFastArraySerializer contract
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	//~End of FFastArraySerializer contract
	
	// --- FFastArraySerializer 必需的模板函数 ---
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBodyPartNetInfoEntry, FBodyPartNetInfoList>(BodyPartNetInfos, DeltaParms, *this);
	}
	friend UHitReactionComponent;
private:
	// 实际存储数据的数组
	UPROPERTY()
	TArray<FBodyPartNetInfoEntry> BodyPartNetInfos;

	UPROPERTY(NotReplicated)
	TObjectPtr<UHitReactionComponent> OwnerHitComponent;
};

// --- 必需的模板特化 ---
// 告知UE引擎FBodyPartNetInfoList结构体拥有自定义的网络序列化方法（NetDeltaSerialize）
template<>
struct TStructOpsTypeTraits<FBodyPartNetInfoList> : public TStructOpsTypeTraitsBase2<FBodyPartNetInfoList>
{
	enum
	{
		WithNetDeltaSerializer = true,
	};
};

// 运行时的部位受击状态信息，和网络层数据拆分出来
USTRUCT(Blueprintable)
struct FBodyPartRuntimeInfo
{
	GENERATED_BODY()

	// 对应的部位名称 [策划自定义名称]
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	FName BodyPartName;

	// 当前部位的血量
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	float CurrentHealth = 0.0f;

	// 当前部位的最大血量
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	float MaxHealth = 0.0f;

//#if HIT_WITH_NEW_PLAN == 0
	// 对应的Socket Name
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	FName SocketName;
// 
// 	// 对应的单独部位配置索引
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	int32 SeparateBodyPartIndex = -1;
// 
// 	// 对应的组合部位配置索引
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	int32 CombinationBodyPartIndex = -1;
// 
// 	// 对部位血量的伤害倍率系数
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	float PartDamageMultip = 1.f;
// 
// 	// 对主体血量的伤害倍率系数
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	float MainDamageMultip = 1.f;
// 
// 	// 扛爆炸伤害系数 [接收爆炸伤害=（1-扛爆炸伤害系数）*爆炸物伤害]
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	float ExplosionResistanceFactor = 0.f;
// 
// 	// 是否已经触发了部位破坏，避免重复触发，后续如果有多重破坏的情况再优化
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	bool AlreadyDestoried = false;
// 
// 	// 是否已经触发了部位断肢，避免重复触发
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	bool AlreadyDismembered = false;
// 
// 	// 正常状态下的材质插槽名
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	FName NormalMeshMaterialSlotName;
// 
// 	// 记录正常状态下的显示材质
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	TObjectPtr<UMaterialInterface> NormalMeshVisableStateMaterial = nullptr;
// 
// 	// 部位破坏时的材质插槽名
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	FName DismemberMeshMaterialSlotName;
// 
// 	// 记录断肢状态下的显示材质
// 	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
// 	TObjectPtr<UMaterialInterface> DismemberMeshVisableStateMaterial = nullptr;
//#endif // idef
	
	// 存储对应的部位数据索引，既是自己的标号索引，又是网络同步数组或者数据配置里面的索引
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	int32 BodyPartIndex = -1;

	// 是否已经触发了部位破坏，避免重复触发，后续如果有多重破坏的情况再优化
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	bool IsDestoried = false;

	// 是否已经触发了部位断肢，避免重复触发
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	bool IsDismembered = false;

	// 是否已经触发了爆炸受击，避免效果重复触发
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	bool IsInExplosionDamageState = false;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	bool HasNewNetData = false;

	// 对应生成的断肢，后续如果断肢生命周期跟随本体，可以使用此方式，直接关联一个断肢组件
	//UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	//TObjectPtr<USkeletalMeshComponent> DetachedMeshComponent = nullptr;

	// 伤害倍率系数
	//UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	//float DamageMultip = 1.f;

	// 护甲等级
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	int32 ArmorLevel = 0;

	// 部位类型汇总值 [便于范围伤害时进行部位判断]
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "RuntimeInfo")
	int32 TotalBodyPartType = 0;


	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const FName& InSocketName) const
	{
#if HIT_WITH_NEW_PLAN == 1
		return !InSocketName.IsNone() && InSocketName == BodyPartName;
#else
		return !InSocketName.IsNone() && InSocketName == SocketName;
#endif
	}

	// 获取对应的受击倍率系数
	//float GetDamageMultip() const;

	// 获取对应的护甲等级
	//int32 GetArmorLevel() const;

	// 获取BodyPartHitInfo
	const FBodyPartHitInfo* GetBodyPartHitInfo(UHitReactionDataAsset* HitReactionData) const;

	// 获取实际的断肢部位 【如果缺省就返回第一个】
	FName GetActualDismemberBone(UHitReactionDataAsset* HitReactionData);

	// 部位破坏时获取实际的隐藏骨骼 【如果缺省就返回第一个】
	TArray<FName> GetActuralHiddenBonesFromDestory(UHitReactionDataAsset* HitReactionData);

	// 获取相关联的骨骼 【组合部位是组合的多个骨骼】
	TArray<FName> GetAssociatedSocketNames(UHitReactionDataAsset* HitReactionData) const;

	// 播放特定类型的特效
	void PlayTargetTypeEffect(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionEffectType TargetEffectType, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator);

	// 播放特定类型的特效
	void PlayTargetTypeEffect(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionEffectType TargetEffectType, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator);

	// 播放特定类型的贴花
	void PlayTargetTypeDecal(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionDecalType TargetDecalType, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator, float LifeSpan = 5.0f);

	// 播放特定类型的音效
	void PlayTargetTypeSound(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, AActor* Owner, EHitReactionSoundType TargetSoundType);

	// 获取对应的抗爆炸伤害系数
	float GetExplosionResistanceFactor(const UHitReactionDataAsset* HitReactionData) const;

	// 获取部位伤害系数
	float GetPartDamageMultip(const UHitReactionDataAsset* HitReactionData) const;

	// 获取主体伤害系数
	float GetMainDamageMultip(const UHitReactionDataAsset* HitReactionData) const;
};

// 主体状态运行时相关信息，和网络层数据拆分出来，便于后续做伤害预表现
// USTRUCT(BlueprintType)
// struct FMainPartRuntimeInfo
// {
// 	GENERATED_BODY()
// 
// 	// 当前的总体血量
// 	UPROPERTY(BlueprintReadWrite, Category = "RuntimeInfo")
// 	float CurrentHealth = 0.0f;
// 
// 	// 是否已经执行了死亡处理流程
// 	UPROPERTY(BlueprintReadWrite, Category = "RuntimeInfo")
// 	bool IsApplyDeathExecuted = false;
// 
// 	// 是否已经执行了特殊死亡流程
// 	UPROPERTY(BlueprintReadWrite, Category = "RuntimeInfo")
// 	bool IsSpecialDeathEffectExecuted = false;
// 
// 	// 是否已经执行了死亡Ragdoll
// 	UPROPERTY(BlueprintReadWrite, Category = "RuntimeInfo")
// 	bool IsRagdollExecuted = false;
// 
// 	void Reset()
// 	{
// 		CurrentHealth = 0.0f;
// 		IsApplyDeathExecuted = false;
// 		IsSpecialDeathEffectExecuted = false;
// 		IsRagdollExecuted = false;
// 	}
// };

#pragma region 溶解效果常量定义

// 溶解效果常量定义
namespace NeonDissolveConstants
{
	// 溶解参数最小值（初始值，完全不溶解时的值）
	constexpr float DISSOLVE_MIN_VALUE = 0.0f;

	// 溶解参数最大值（完全溶解时的值）
	constexpr float DISSOLVE_MAX_VALUE = 1.0f;

	// 溶解参数消失值（怪物完全消失时的值）
	constexpr float DISSOLVE_DISAPPEAR_VALUE = 2.0f;

	// 材质参数名（用于控制溶解效果）
	const FName DISSOLVE_PARAMETER_NAME = TEXT("DeathFadeOut");

	// 材质参数名（用于设置溶解距离）
	const FName FADE_DISTANCE_PARAMETER_NAME = TEXT("FadeDistance");
}

#pragma endregion

/// <summary>
/// Neon Hit Setting
/// </summary>
UCLASS(MinimalAPI, Config = Game, DefaultConfig, meta = (DisplayName = "Neon Hit Settings"))
class UNeonHitSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	UNeonHitSettings(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	static const UNeonHitSettings* Get() { return GetDefault<UNeonHitSettings>(); }

	// 获取对应受击反应，如果找不到，则会使用默认的受击反应
	const FDamageTypeWithReaction* GetDamageTypeWithReaction(const FGameplayTag& DamageTypeTag) const;

	// AI尸体管理器配置
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Corpse Manager")
	FCorpseManagerInfo CorpseManagerInfo;

	// 死亡后Ragdoll状态下，物理冲量施加的冷却时间（秒）。在冷却时间内，不会对尸体施加新的物理冲量，避免受到过多冲量力的作用
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Death Hit Response", meta = (ClampMin = "0.0"))
	float ImpulseCooldownTime = 1.0f;

	// 死亡冲量的向上角度范围（度），X为最小值，Y为最大值，确保尸体或残值向上弹飞而不是坠入地下。默认值为0度到45度
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Death Ragdoll")
	FVector2D MinUpwardAngleRange = FVector2D(0.0f, 45.0f);

	//阻止通用死亡表现流程Tag  不走Hit表那套 配合业务使用
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Death Tag")
	FGameplayTag BlockGeneralDeathTag;

	// 死亡溶解效果配置（全局设置）
	// 溶解速度（单位：单位/秒）
	// 【说明】所有AI怪物统一使用此溶解速度
	// 【计算公式】DissolveDuration = DissolveDistance / DissolveSpeed
	// 【示例】如果 DissolveSpeed = 100，DissolveDistance = 200，则 DissolveDuration = 2.0 秒
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Death Dissolve", meta = (ClampMin = "1.0", ForceUnits = "单位/秒"))
	float DissolveSpeed = 100.0f;

	
protected:
	// 配置伤害Tag和对应的受击反应
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Hit", meta = (TitleProperty = DamageTypeTag))
	TArray<FDamageTypeWithReaction> DamageTypeWithReactions;
	
	// 如果没配置对应的伤害Tag，默认执行的受击反应
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Hit")
	FDamageTypeWithReaction DefaultHitReaction;
};

/**
 * @brief Tick 相关状态变量结构体
 * 用于替代定时器机制，统一管理所有延迟和更新逻辑
 */
USTRUCT()
struct FDeathRagdollTickState
{
	GENERATED_BODY()

	// 溶解延迟启动相关
	float DissolveDelayStartTime = -1.0f;  // 延迟启动溶解的开始时间，-1 表示未设置
	float DissolveDelayDuration = 0.0f;     // 延迟启动溶解的持续时间

	// 关闭物理延迟相关
	float DisablePhysicsStartTime = -1.0f;   // 延迟关闭物理的开始时间，-1 表示未设置
	float DisablePhysicsDuration = 0.0f;    // 延迟关闭物理的持续时间

	// CCD 停止延迟相关
	float StopCCDStartTime = -1.0f;          // 延迟停止CCD的开始时间，-1 表示未设置
	float StopCCDDuration = 0.0f;            // 延迟停止CCD的持续时间

	// 暂停动画延迟相关
	float PauseAnimStartTime = -1.0f;        // 延迟暂停动画的开始时间，-1 表示未设置
	float PauseAnimDuration = 0.0f;          // 延迟暂停动画的持续时间

	// 延迟执行冲量相关（下一帧执行）
	bool bApplyImpulseNextTick = false;  // 是否在下一帧执行冲量
	FVector PendingImpulse = FVector::ZeroVector;  // 待执行的冲量
	FName PendingBoneName = NAME_None;  // 待执行的骨骼名称
	bool PendingVelChange = false;  // 待执行的冲量是否使用速度变化

	// 重置所有状态
	void Reset();

	// ========== 溶解延迟相关方法 ==========
	// 设置溶解延迟启动
	void SetDissolveDelay(float CurrentTime, float Duration);

	// 清理溶解延迟状态
	void ClearDissolveDelay();

	// 检查溶解延迟是否已设置
	bool IsDissolveDelaySet() const;

	// ========== 关闭物理延迟相关方法 ==========
	// 设置延迟关闭物理
	void SetDisablePhysicsDelay(float CurrentTime, float Duration);

	// 清理关闭物理延迟状态
	void ClearDisablePhysicsDelay();

	// 检查关闭物理延迟是否已设置
	bool IsDisablePhysicsDelaySet() const;

	// ========== 停止CCD延迟相关方法 ==========
	// 设置延迟停止CCD
	void SetStopCCDDelay(float CurrentTime, float Duration);

	// 清理停止CCD延迟状态
	void ClearStopCCDDelay();

	// 检查停止CCD延迟是否已设置
	bool IsStopCCDDelaySet() const;

	// ========== 暂停动画延迟相关方法 ==========
	// 设置延迟暂停动画
	void SetPauseAnimDelay(float CurrentTime, float Duration);

	// 清理暂停动画延迟状态
	void ClearPauseAnimDelay();

	// 检查暂停动画延迟是否已设置
	bool IsPauseAnimDelaySet() const;

	// ========== 下一帧执行冲量相关方法 ==========
	// 设置下一帧执行冲量
	void SetApplyImpulseNextTick(const FVector& Impulse, const FName& BoneName, bool bVelChange);

	// 清理下一帧执行冲量状态
	void ClearApplyImpulseNextTick();

	// 检查是否需要在下一帧执行冲量
	bool IsApplyImpulseNextTickSet() const;
};

// 运行时的主体Ragdoll状态参数信息
UCLASS(Blueprintable)
class  UDeathRagdollRuntimeInfo : public UObject
{
	GENERATED_BODY()
public:
	// 击中的骨骼
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	FName HitBoneName = NAME_None;

	// 缓存攻击的输入冲量值
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	float InputImpulseValue = 0.0f;

	// 缓存攻击时的受击方向
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	FVector InputHitDirection = FVector::ZeroVector;

	// 缓存攻击时的造成者
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	TObjectPtr<AActor> DamageInstigator = nullptr;

	// 缓存致死那一帧对应的速度
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	FVector VelocityWhenDead = FVector::ZeroVector;

	// 缓存Owner
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	TObjectPtr<AActor> Owner = nullptr;

	// 缓存Owner的名字（用于在Owner为空时仍能输出名字，仅临时存储）
	UPROPERTY(Transient)
	FString OwnerName;

	// 缓存Owner的Mesh组件
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	TObjectPtr<USkeletalMeshComponent> RootMeshComponent = nullptr;

	// 缓存数据配置文件
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RuntimeInfo")
	TObjectPtr<UHitReactionDataAsset> HitReactionData = nullptr;

	// 缓存的 HitReactionComponent 引用（由 UHitReactionComponent 设置）
	UPROPERTY(Transient)
	TObjectPtr<UHitReactionComponent> HitReactionComponent = nullptr;

	// 死亡动画播放结束委托
	FOnMontageEnded DeathMontageEndedDelegate;

	// Blendout委托
	FOnMontageBlendingOutStarted DeathMontageBlendingOutDelegate;

	// 溶解效果启动委托（当 StartDissolveEffect 被调用时广播，供外部监听，如 ANeonDismemberPart）
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDissolveEffectStarted);
	FOnDissolveEffectStarted OnDissolveEffectStarted;

	// Ragdoll物理被关闭时的委托（用于通知断肢等同步关闭物理）
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRagdollPhysicsDisabled);
	FOnRagdollPhysicsDisabled OnRagdollPhysicsDisabled;

	FName MeshDefaultCollisionProfileName = NAME_None;

	FTransform CachedMeshRelativeTransform;

	ECollisionEnabled::Type CachedMeshCollisionEnabled = ECollisionEnabled::NoCollision;

	// 初始化对象
    void Initialize();

	// 状态重置
	void Reset();

	// 应用死亡
	void ApplyDeath();

	void UnapplyDeath();

	void CopyDataFrom(UDeathRagdollRuntimeInfo* Src);

	// 选择死亡动画（服务器端和客户端共用逻辑）
	UAnimMontage* SelectDeathAnimation();

	// 进入Ragdoll
	void EnterRagdoll(bool AddImpluse);

	// 施加物理冲量并更新冷却时间（封装AddImpulse和LastImpulseTime更新操作）
	void ApplyImpulseAndUpdateTime(const FVector& Impulse, const FName& BoneName, bool bVelChange = false);

	// 延迟一帧施加物理冲量并更新冷却时间
	void ApplyImpulseAndUpdateTimeDelayed(const FVector& Impulse, const FName& BoneName, bool bVelChange = false);

	// 延迟执行冲量的内部方法（供定时器调用，使用BindUFunction传递参数）
	UFUNCTION()
	void ApplyImpulseAndUpdateTimeDelayed_Internal(FVector Impulse, FName BoneName, bool bVelChange);

	// 计算溶解距离
	// 【功能】根据配置方式计算溶解距离
	// 【计算方式】
	//   - 手动配置：如果 DissolveDistance > 0，使用配置值
	//   - 自动计算：如果 DissolveDistance <= 0，基于 Actor Bounds 高度（Z轴）自动计算
	// 【参数说明】DissolveInfo: 溶解配置信息
	// 【返回值】计算出的溶解距离（厘米）
	float CalculateDissolveDistance(const FDeathDissolveInfo& DissolveInfo) const;

	// 计算溶解时长
	// 【功能】根据溶解距离和全局溶解速度自动计算溶解时长
	// 【计算公式】DissolveDuration = DissolveDistance / DissolveSpeed
	// 【参数说明】DissolveDistance: 溶解距离（厘米）
	// 【返回值】计算出的溶解时长（秒）
	float CalculateDissolveDuration(float DissolveDistance) const;

	// 完成溶解效果（清理资源）
	void FinishDissolveEffect();

	// 重置溶解效果（用于回收池或死亡状态回滚）
	void ResetDissolveEffect(bool bRestoreVisible = true);

	// 启动溶解效果（供外部调用，如 ANeonDismemberPart）
	// @param OverrideDelayTime 可选的延迟时间，如果 >= 0 则使用此值覆盖配置中的 DissolveStartDelay
	void StartDissolveEffect(float OverrideDelayTime);

	// 启动溶解效果（无参数版本，供 SetTimer 使用，使用配置中的延迟时间）
	UFUNCTION()
	void StartDissolveEffect();

	// 检查溶解效果是否已启动
	bool IsDissolveStarted() const;

	// 检查溶解效果是否已完成
	bool IsDissolveFinished() const;

	// 获取溶解开始时间
	float GetDissolveStartTime() const;

	// 获取计算出的溶解时长
	UFUNCTION(BlueprintCallable, Category = "Death Dissolve")
	float GetCalculatedDissolveDuration() const { return CalculatedDissolveDuration; }

	// 避免重复执行 
	bool DeathRagdollExecuted = false;

	// 是否已经关闭了物理响应（用于判断是否需要重新启用）
	bool bPhysicsDisabled = false;

	// 上次施加物理冲量的时间（用于冷却时间检查）
	float LastImpulseTime = -1.0f;

	// 仅关闭Ragdoll物理和碰撞，不恢复动画模式和Transform，用于"尸体静止但保持当前姿势"
	UFUNCTION()
	void DisableRagdollPhysics();

	// 重新启用Ragdoll物理响应（当尸体被击中时调用）
	UFUNCTION()
	void EnableRagdollPhysics();

	// 死亡动画混合开始回调（用于替代lambda）
	UFUNCTION()
	void OnDeathMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	// 死亡动画结束回调（用于替代lambda）
	UFUNCTION()
	void OnDeathMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// Tick 函数，由 UHitReactionComponent 的 TickComponent 调用
	void Tick(float DeltaTime);

protected:
	// 延迟启动溶解效果（用于未找到死亡动画或直接进入Ragdoll的情况）
	// 使用 DissolveDelayWhenNoAnim 作为延迟时间
	void StartDissolveEffectWithDelayWhenNoAnim();

	// 退出Ragdoll
	void ExitRagdoll();

	// 是否开启CCD检测
	void EnableContinuousCollisionDetection(float StopTime);

	// 停止CCD检测
	void StopContinuousCollisionDetection();

	// 延迟关闭动画更新
	void DelayPauseRootMotionMeshAnim(float PauseTime);

	void PauseRootMotionMeshAnim();

	bool bDeathApplied = false;

	// ========== 死亡溶解效果相关 ==========
	// 溶解材质实例动态数组（存储所有支持溶解的材质）
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DissolveMaterials;

	// 溶解开始时间（用于计算溶解进度）
	float DissolveStartTime = 0.0f;

	// 是否已经开始溶解
	bool bDissolveStarted = false;

	// 是否已经完成溶解（用于防止重复执行）
	bool bDissolveFinished = false;

	// 计算出的溶解时长（秒）- 由 DissolveDistance / DissolveSpeed 计算得出
	float CalculatedDissolveDuration = 0.0f;

	// 更新溶解进度（由 Tick 调用）
	void UpdateDissolveEffect();

	// ========== Tick 相关状态变量（替代定时器） ==========
	UPROPERTY()
	FDeathRagdollTickState TickState;
};

#pragma region DeathAnimationChooser
// Death animation ChooserTable filter parameters (input for CHT evaluation)
USTRUCT(BlueprintType)
struct FDeathAnimChooserFilterParameters
{
	GENERATED_USTRUCT_BODY()
	
	// 1 Is character injured
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Death)
	bool bIsInjured = false;
	
	// 2 Injured flags for full compatibility
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Death)
	ENeonAILimbInjuredFlags InjuredFlags = ENeonAILimbInjuredFlags::None;

	// 3 Death hit direction (for 4-directional death animation selection)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Death)
	EHitAnimDirection DeathHitDirection = EHitAnimDirection::Default;

	// 4 Hit BodyPartName
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Death)
	FName HitBodyPartName = NAME_None;
	
	// Owner object for Chooser evaluation (for rewind support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Death)
	TObjectPtr<UObject> Owner = nullptr;
};

// Death animation playback parameters (output from CHT evaluation)
// TODO: Currently PlayRate is controlled by FDeathRagdollInfo.PlayRate, may need to integrate with CHT output in the future
USTRUCT(BlueprintType)
struct FDeathAnimPlaybackParams
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death")
	float PlayRate = 1.0f;
};

#pragma endregion

#pragma region HitAnimationChooser

// Hit animation ChooserTable filter parameters (input for CHT evaluation)
USTRUCT(BlueprintType)
struct FHitAnimChooserFilterParameters
{
	GENERATED_USTRUCT_BODY()

	// Character rotation mode
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit")
	ECharacterRotationMode CharacterRotationMode = ECharacterRotationMode::Pivotal;
	
	// 1 Hit level tags (e.g., Hit.Level.1, Hit.Level.2) 
	// (Constructed By FString HitLevels to Support Pattern Matching)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit", meta = (Categories = "Hit.Level"))
	FGameplayTagContainer HitLevelTags;

	// 2 Hit body part name (from CustomBodyPartName in config)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit")
	FName HitBodyPartName = NAME_None;

	// 3 Dismembered body part tags (only valid for dismembered hits, from DismemberedEventTag)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit", meta = (Categories = "Monster.Injured"))
	FGameplayTagContainer DismemberedBodyPartTags;

	// 4 Hit direction Enumeration
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit")
	EHitAnimDirection HitDirection = EHitAnimDirection::Default;

	// 5 Is character in air
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite,Category = "Hit")
	bool bIsInAir = false;
	
	// 6 Injured flags (limb injury state)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit")
	ENeonAILimbInjuredFlags InjuredFlags = ENeonAILimbInjuredFlags::None;

	// Owner object for Chooser evaluation (for rewind support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Hit")
	TObjectPtr<UObject> Owner = nullptr;
};

// Hit animation playback parameters (output from CHT evaluation)
// Inherits from FAnimSkillParams for unified Bake/Sort system (learned from VMM_Locomotion)
USTRUCT(BlueprintType)
struct FHitAnimPlaybackParams : public FAnimSkillParams
{
	GENERATED_USTRUCT_BODY()
	
	// Animation start section name (hit-specific parameter)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	FName StartSectionName = NAME_None;
	
	// Should execute on server (hit-specific parameter)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool IsServerInclude = true;
	
	FHitAnimPlaybackParams()
		: FAnimSkillParams()
		, StartSectionName(NAME_None)
		, IsServerInclude(true)
	{
	}
};

#pragma endregion

#pragma region SpawnAnimationChooser

// Spawn animation ChooserTable filter parameters (input for CHT evaluation)
USTRUCT(BlueprintType)
struct FSpawnAnimChooserFilterParameters
{
	GENERATED_USTRUCT_BODY()
	
	// 1 Spawn type (e.g., Default, Underground, FromPortal)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Born")
	ENeonAISpawnType SpawnType = ENeonAISpawnType::Default;

	// Owner object for Chooser evaluation (for rewind support)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Born")
	TObjectPtr<UObject> Owner = nullptr;
};

// Spawn animation playback parameters (output from CHT evaluation)
USTRUCT(BlueprintType) 
struct FSpawnAnimPlaybackParams
{
	GENERATED_USTRUCT_BODY()
	
	// Animation play rate (maps to BroadcastPlayAnimMontage's InPlayRate parameter)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Born")
	float PlayRate = 1.0f;
	
	// Animation start section name (maps to BroadcastPlayAnimMontage's StartSectionName parameter)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Born")
	FName StartSectionName = NAME_None;
	
	// Should execute on server (maps to BroadcastPlayAnimMontage's bServerInclude parameter)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Born")
	bool bShouldRunOnServer = true;
	
	// Should tick pose and refresh bones (for special spawn cases)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Born",meta = (EditCondition = "bShouldRunOnServer",EditConditionHides = "true"))
	bool bTickPoseAndRefreshBones = false;
	
	// Delay time before showing character (for underground spawn, etc.)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Born")
	float ShowDelayTime = 0.0f;
	
	bool IsValid() const { return PlayRate > 0.0f; }
	
	// 重置到默认值
	void Reset()
	{
		PlayRate = 1.0f;
		StartSectionName = NAME_None;
		bShouldRunOnServer = true;
		bTickPoseAndRefreshBones = false;
		ShowDelayTime = 0.0f;
	}
};

#pragma endregion

/**
 *  定义一些公共的数据方法
 */
UCLASS(MinimalAPI)
class UNeonHitCommon : public UBlueprintFunctionLibrary
{
	GENERATED_UCLASS_BODY()
public:

	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UHitReactionComponent* GetHitReactionComponent(AActor* Actor);

	// 获取 DeathRagdollRuntimeInfo（从Actor获取）
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UDeathRagdollRuntimeInfo* GetDeathRagdollRuntimeInfo(AActor* Actor);

#pragma region CommonFunction
	
	// 初始化BodyPartRuntimeInfo信息，受击组件和断肢都需要调用
	// IncludedBones 对应限制的骨骼范围
#if HIT_WITH_NEW_PLAN == 0
	static void InitBodyPartRuntimeInfo(UHitReactionDataAsset* HitReactionData, const TArray<FName>& IncludedBones, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos);

	// 初始化骨骼和材质对应关系
	static void InitBodyPartMaterial(const UHitReactionDataAsset* HitReactionData, USkeletalMeshComponent* ParentMesh, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos);
#endif
	// 断肢实现，放在这是因为受击组件和断肢Actor都需要调用
	static void BodyPartDismemberImpl(UWorld* RefWorld, USkeletalMeshComponent* ParentMesh, UHitReactionDataAsset* HitReactionData, const FName& BoneName, const FVector& HitDirection, float DiffImpulse, TArray<FName>& BrokenBones);

	// 部位破坏实现，放在这里是因为受击组件和断肢Actor都需要调用
	static void BodyPartDestoriedImpl(UWorld* RefWorld, USkeletalMeshComponent* ParentMesh, UHitReactionDataAsset* HitReactionData, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos, int32 DestoriedBoneIndex, const FVector& HitLocation, TArray<FName>& BrokenBones, TMap<FString, TObjectPtr<UMaterialInstanceDynamic>>& MaterialMaskMap);

#if HIT_WITH_NEW_PLAN == 0
	// 更新部位破坏状态 [如果是单个部位，只更新自己、如果是组合部位，需更新和自己相关的部位]
	static void UpdateBodyPartDestoryState(const FName& TargetBoneName, bool TargetDestoryState, const UHitReactionDataAsset* HitReactionData, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos);
#endif
	// 应用死亡后的冲量表现 [受击组件和断肢Actor通用]
	static void ApplyDeathImpulse(UWorld* RefWorld, const FDeathHitResponseInfo& DeathHitResponseInfo, USkeletalMeshComponent* RootMesh, ENeonDamageType NeonDamageType, const FVector& HitLocation, const FVector& DamageOrigin, float HitImpulse, const FVector& ImpactNormal = FVector::ZeroVector, const FName& BoneName = NAME_None,
		const FDeathRagdollInfo* DeathRagdollInfo = nullptr, const FNeonCommonDamageConfig* CommonDamageInfo = nullptr, const FNeonAIDamageData* AIDamageData = nullptr, float OverlayDismemberImpulse = 0.0f);

	// 确保冲量方向至少向上指定角度，只调整垂直方向（Z轴），保持水平方向（X、Y轴）不变
	// 角度范围从UNeonHitSettings的MinUpwardAngleRange获取，X为最小角度，Y为最大角度，会在范围内随机选择
	// OutUsedAngle: 输出参数，返回实际使用的向上角度（度）
	static FVector EnsureUpwardImpulseDirection(const FVector& OriginalDirection, float* OutUsedAngle = nullptr);

#if WITH_EDITOR
	// 输出死亡冲量的调试信息（仅在编辑器有效）
	static void DebugPrintDeathImpulseInfo(USkeletalMeshComponent* RootMesh, const FVector& DeathImpulse, const FName& AppliedBoneName, float HitImpulse, 
		const FDeathHitResponseInfo* DeathHitResponseInfo = nullptr, const FDeathRagdollInfo* DeathRagdollInfo = nullptr, 
		const FNeonCommonDamageConfig* CommonDamageInfo = nullptr, const FNeonAIDamageData* AIDamageData = nullptr, 
		float OverlayDismemberImpulse = 0.0f, float UpwardAngle = -1.0f);
	
	// 绘制死亡冲量的线状图形（仅在编辑器有效）
	// UpwardAngle: 向上角度（度），如果为负值则不显示
	static void DebugDrawDeathImpulse(UWorld* World, USkeletalMeshComponent* RootMesh, const FVector& DeathImpulse, const FName& AppliedBoneName, float HitImpulse, 
		float TotalMass, int32 BodyCount, const FString& ObjectName, const FString& DismemberPartName, float UpwardAngle = -1.0f);
	
	// 绘制EnterRagdoll中的死亡冲量调试图形（仅在编辑器有效）
	// UpwardAngle: 向上角度（度），如果为负值则不显示
	static void DebugDrawEnterRagdollImpulse(USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, float InputImpulseValue, AActor* Owner, float UpwardAngle = -1.0f);
	
	// 绘制残肢（ANeonDismemberPart）的冲量调试图形（仅在编辑器有效，使用粉色）
	// UpwardAngle: 向上角度（度），如果为负值则不显示
	static void DebugDrawDismemberPartImpulse(UWorld* World, USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, float HitImpulse, const AActor* Owner, float UpwardAngle = -1.0f);
	
	// 绘制冲量调试图形的公共方法（仅在编辑器有效，由其他调试方法内部调用）
	// UpwardAngle: 向上角度（度），如果为负值则不显示
	static void DebugDrawImpulseInternal(UWorld* World, USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, 
		float HitImpulse, float TotalMass, int32 BodyCount, const FString& ObjectName, const FString& AdditionalInfo, const FColor& LineColor, const FColor& TextColor, float UpwardAngle = -1.0f);
	
	// 输出Ragdoll物理状态变化的调试信息（仅在编辑器有效）
	static void DebugPrintRagdollPhysicsState(UWorld* World, AActor* Owner, USkeletalMeshComponent* RootMeshComponent, bool bEnablePhysics);
	
	// 检查SetSimulatePhysics后物理体是否自动获得了速度（仅在编辑器有效）
	static void DebugCheckPhysicsVelocityAfterSetSimulatePhysics(USkeletalMeshComponent* RootMeshComponent, AActor* Owner, const FString& ContextName, float AdditionalInfo = 0.0f);
#endif

	static void PlayEffectAtLocation(const UObject* WorldContextObject, const FHitReactionEffectInfo& HitReactionEffectInfo, const FVector& Location, const FRotator& Rotation);
	static void PlayEffectAttached(const UObject* WorldContextObject, const FHitReactionEffectInfo& HitReactionEffectInfo, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation);
	static void PlayDecalAttached(const UObject* WorldContextObject, const FHitReactionDecalInfo& HitReactionDecalInfo, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator);
	static void PlayTargetTypeSound(const UObject* WorldContextObject, AActor* Owner, const FHitReactionSoundInfo& HitReactionSoundInfo);
#if HIT_WITH_NEW_PLAN == 0
	// 对断肢部位进行材质替换
	static void ApplyMaterialReplaceForLimb(UHitReactionDataAsset* HitReactionData, USkeletalMeshComponent* ParentMesh, const FName& TargetBoneName, const TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos);
#endif
	// 材质MaskID内部修改函数 【美术新方案】,如果选reset，则重置到0
	static NEONGAME_API void ApplyMaterialMaskIDChange(const TArray<FMaterialMaskConfigInfo>& MaterialMaskConfigInfos, TMap<FString, TObjectPtr<UMaterialInstanceDynamic>>& MaterialMaskMap, bool IsRest = false);

	// Global ApplyDamage function
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API FNeonDamageResult ApplyDamage(AActor* Target, const FNeonDamageContext& DamageContext);
	
	// Evaluate death animation ChooserTable - returns selected AnimMontage
	// TODO: Parameters are not fully utilized in current logic
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UAnimMontage* EvaluateDeathAnimationChooser(UChooserTable* DeathChooser, FDeathAnimChooserFilterParameters& FilterParams);

	// Evaluate hit animation ChooserTable - returns selected AnimMontage, playback parameters output via reference
	// Note: OutPlaybackParams.Index is automatically filled by CHT after evaluation
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UAnimMontage* EvaluateHitAnimationChooser(UChooserTable* HitChooser, const FHitAnimChooserFilterParameters& FilterParams, FHitAnimPlaybackParams& OutPlaybackParams);
	
	// Get CHT result by index; Server gets Index after CHT evaluation, client uses Index to fetch result from CookedResults
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UAnimMontage* GetHitAnimByIndex(UChooserTable* HitChooser, int32 ResultIndex, FHitAnimPlaybackParams& OutPlaybackParams);
	
	// Bake CHT output parameters; Must be called in editor to fill Index for each row in ChooserTable
	// Main function: initializes ParamsNum and calls recursive helper
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API void BakeHitAnimChooserParams(UChooserTable* InChooserTable, int32& ParamsNum);
	
	// Recursive helper for BakeHitAnimChooserParams (handles nested choosers)
	// Learned from VMM_Library::OnBakeChooserOutputLocomotionParams
	static NEONGAME_API void OnBakeHitAnimChooserParams(UChooserTable* InChooserTable, int32& ParamsNum, FHitAnimPlaybackParams& InParams);
	
	// Sort CHT params index; Re-assigns Index and collects all params into array
	// Main function: calls recursive helper
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API void SortHitAnimChooserParams(UChooserTable* InChooserTable, int32& InIndex, TArray<FHitAnimPlaybackParams>& OutParams);
	
	// Recursive helper for SortHitAnimChooserParams (handles nested choosers)
	// Learned from VMM_Library::OnSortChooserLocomotionParamsIndex
	static NEONGAME_API void OnSortHitAnimChooserParams(UChooserTable* InChooserTable, int32& InIndex, TArray<FHitAnimPlaybackParams>& OutParams);

	// Evaluate spawn animation ChooserTable - returns selected AnimMontage, playback parameters output via reference
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static NEONGAME_API UAnimMontage* EvaluateSpawnAnimationChooser(UChooserTable* SpawnChooser, const FSpawnAnimChooserFilterParameters& FilterParams, FSpawnAnimPlaybackParams& OutPlaybackParams);

	// 默认打开，可以通过命令行强制关闭
	UFUNCTION(BlueprintCallable, Category = "NeonHitCommon")
	static bool IsDeathRagdollEnable();

	static FNetworkGUID GetActorNetGUID(const AActor* Actor);
	// 获取所有子骨骼名
	static TArray<FName> GetAllChildBones(const USkeletalMesh* SkeletalMesh, const FName& BoneName);

	// 比较两个数组是否包含相同元素（忽略顺序和重复）
	static NEONGAME_API bool AreArraysEqualUnordered(const TArray<FName>& ArrayA, const TArray<FName>& ArrayB);

	// 判断A是否包含B的所有元素（B可以是A的子集）,不考虑重复元素个数
	static NEONGAME_API bool ContainsAllElements(const TArray<FName>& ArrayA, const TArray<FName>& ArrayB);

protected:
#if HIT_WITH_NEW_PLAN == 0
	// 查找或者添加元素FBodyPartRuntimeInfo
	static FBodyPartRuntimeInfo& FindOrAddElementByName(TArray<FBodyPartRuntimeInfo>& Array, const FName& SearchName);
#endif
	// 获取所有子骨骼名
	static void GetAllChildBonesRecursive(const FReferenceSkeleton& RefSkeleton, int32 ParentBoneIndex, TArray<FName>& OutChildBones);

	// 骨骼姿态复制
	static void CopyPoseFromSkeletalComponent(USkeletalMeshComponent* InComponentToCopy, USkeletalMeshComponent* OutTargetComponent);

#pragma endregion
};
