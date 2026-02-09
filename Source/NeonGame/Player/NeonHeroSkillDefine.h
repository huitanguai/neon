// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/TrainCamera/UltimateTrainCamerData.h"
#include "NeonHeroSkillDefine.generated.h"


class UNeonUltimateLaunchPolicyBase;
class ANeonTrainCarriageBase;
class ALyraCharacter;
class ULyraInventoryItemDefinition;
class UUserWidget;
class UGroomAsset;
class UGroomBindingAsset;


//角色技能类型
UENUM(Blueprintable)
enum class ENeonHeroSkillType : uint8
{
	HST_Replaceable = 0 UMETA(DisplayTime = "替换"),
	HST_Core		= 1 UMETA(DisplayTime = "核心"),
	HST_Ultimate	= 2 UMETA(DisplayTime = "大招"),
	HST_Passive		= 3 UMETA(DisplayTime = "被动"),
	HST_Other		= 4 UMETA(DisplayTime = "其他"),
};

USTRUCT(BlueprintType)
struct FNeonHeroLobbyGroom
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Groom)
	TSoftObjectPtr<UGroomAsset> GroomAsset;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Groom)
	TSoftObjectPtr<UGroomBindingAsset> BindingAsset;
};

USTRUCT(BlueprintType)
struct FNeonHeroLobby
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero")
	TSoftObjectPtr<USkeletalMesh> BodySkeletalMeshAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero")
	TEnumAsByte<EAnimationMode::Type> AnimationMode = EAnimationMode::AnimationSingleNode;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero", meta=(EditCondition = "AnimationMode == EAnimationMode::AnimationSingleNode", EditConditionHides))
	TSoftObjectPtr<UAnimationAsset> AnimationAsset;;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero", meta=(EditCondition = "AnimationMode == EAnimationMode::AnimationBlueprint", EditConditionHides))
	TSoftClassPtr<UAnimInstance> AnimClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero")
	TSoftObjectPtr<USkeletalMesh> HeadSkeletalMeshAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero")
	TMap<FString, FNeonHeroLobbyGroom> HeadGroomMap;
};

// 角色配置
USTRUCT(BlueprintType, meta=(UserTableName="HeroConfig"))
struct FNeonHeroConfig : public FTableRowBase
{
	GENERATED_BODY()
	
	/** ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ID")
	int32 ID = 0;
	
#if WITH_EDITORONLY_DATA
	/** 备注信息，方便在DT表中看到技能名称，业务逻辑不应该使用此字段。 hero的名称及描述应该读物品表。*/
	UPROPERTY(VisibleAnywhere, meta=(DisplayName="备注的名称", ToolTip="DT表中备注用的，正式的业务系统不应该读取此字段!"), Category=Comment)
	FName CommentString;
#endif
	
	/** 角色性别 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sex")
	bool bHeroSexIsMale = false;

	/** 角色蓝图类 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero", meta = (ExcelIgnore))
	TSoftClassPtr<ALyraCharacter> HeroBPClass;

	/** 角色(大厅展示)参数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero", meta = (ExcelIgnore))
	FNeonHeroLobby HeroLobby;

	/** 替换技能IDList, 三选一 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	TArray<int32> ReplaceableSkillIDs;

	/** 核心技能ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	int32 CoreSkillID = 0;

	/** 大招技能ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultimate")
	int32 UltimateSkillID = 0;

	/** 被动技能IDList 若干个 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passive")
	TArray<int32> PassiveSkillIDs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float MaxHealth = 150.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float MaxEnergyCount = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float EnergyMax = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float MaxMiasmaDefence = 100.f;
	
	/** 展示排序ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	int32 RankId = 0;
	
	/** 是否展示出 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	bool bShow = true;
	
	/** 解锁条件 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	int32 UnlockCondition = 0;
	
	/** 激活条件 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	int32 GetCondition = 0;
	
	/** 背景故事 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	FText BackStory;
	
	/** 跳转界面 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Info")
	int32 LinkTo = 0;
};

// 英雄技能公共配置字段
USTRUCT(BlueprintType)
struct FNeonHeroSkillCommonData
{
	GENERATED_BODY()

	/** 图标纹理资产 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSoftObjectPtr<UTexture2D> SkillIcon;

	/** 技能激活时的持续动画控件 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSubclassOf<UUserWidget> ActiveWidget;

	/** 技能激活事件Tag, 控制SkillWidget激活特效显隐 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FGameplayTag ActivationEventTag;

	/** 冷却/充能事件Tag (战略大招不需要配置) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (Categories = "Ability.Message"))
	FGameplayTag DurationEventTag;

	/** 充能次数改变事件Tag (战略大招不需要配置) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (Categories = "Ability.Message.ChargeChange"))
	FGameplayTag ChargeChangeEventTag;
};
//替换技能绑定插槽的信息
USTRUCT(BlueprintType)
struct FReplaceableSkillAttachedInfo
{
	GENERATED_BODY()

	// 绑定的模型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	TSubclassOf<UMeshComponent>	SkillMesh;

	// 绑定规则
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	EAttachmentRule AttachmentRule = EAttachmentRule::KeepRelative;
	
	// 绑定的插槽名
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	FName AttachedSocketName;

	// 绑定的模型与插槽的位置信息
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	FTransform AttachedSocketTransform;
	
};
// 英雄技能数据
USTRUCT(BlueprintType)
struct FNeonHeroSkillData : public FTableRowBase
{
	GENERATED_BODY()

#if WITH_EDITORONLY_DATA
	/** 备注信息，方便在DT表中看到技能名称，业务逻辑不应该使用此字段。 技能的名称及描述应该读物品表。*/
	UPROPERTY(EditAnywhere, meta=(DisplayName="备注的名称", ToolTip="DT表中备注用的，正式的业务系统不应该读取此字段!"), Category=Comment)
	FName CommentString;
#endif

	/** 技能定义 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSubclassOf<ULyraInventoryItemDefinition> SkillDefinition;

	/** 替换技能角色蓝图 配置重载优先级: DT_HeroSkillData > DT_HeroConfig */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hero")
	TSoftClassPtr<ALyraCharacter> SkillHeroBPClass;

	/** 技能配置公共字段 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Common")
	FNeonHeroSkillCommonData SkillCommonData;

	//初始英雄化替换技能道具到插槽数组
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ReplaceableSkill")
	TArray<FReplaceableSkillAttachedInfo> ReplaceableSkillInfo;
		
	/** 视频ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skill")
	FName VideoId = NAME_None;
};

	
// 战略大招技能数据
USTRUCT(BlueprintType, meta=(UserTableName="UltimateSkillData"))
struct FNeonUltimateSkillData : public FTableRowBase
{
	GENERATED_BODY()

	/** 技能描述 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 ID = 0;
	
#if WITH_EDITORONLY_DATA
	/** 备注信息，方便在DT表中看到技能名称，业务逻辑不应该使用此字段。 技能的名称及描述应该读物品表。*/
	UPROPERTY(VisibleAnywhere, meta=(DisplayName="备注的名称", ToolTip="DT表中备注用的，正式的业务系统不应该读取此字段!"), Category=Comment)
	FName CommentString;
#endif

	/** 技能冷却时间 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 SkillCooldown = 0;
	
	/** 排序字段 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 RankId = 0;
	
	/** 是否显示 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	bool IsShow;

	/** 技能名称 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString UltiName;

	/** 功能介绍 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString FuncDesc;

	/** 所属部门 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString Belong;

	/** 穿甲等级 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString ArmorBreak;

	/** 技能范围 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString EffectArea;
	
	/** 大招展示资源 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString UltiTrainAsset;

	/** 大招展示图标 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString UltiTrainIcon;

	/** 大招背景故事 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString BackStory;

	/** 引用视频Tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ExcelIgnore), Category = "Video")
	FGameplayTag VideoTag;
	
	/** 获得条件 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 GetPath;
	
	/** 跳转界面 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 JumpId;

	/** 消耗道具id */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 CostItem;

	/** 消耗数量 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	int32 CostNum;

	/** 大招描述 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UltimateSkill")
	FString UltiDesc;
	
	/** 技能定义 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta=(ExcelIgnore))
	TSubclassOf<ULyraInventoryItemDefinition> SkillDefinition;
	/** 发射业务实现 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta=(ExcelIgnore))
	TSubclassOf<UNeonUltimateLaunchPolicyBase> LaunchPolicy;
	/** 战略大招的车厢Actor */
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta=(ExcelIgnore))
	TSubclassOf<ANeonTrainCarriageBase> TrainCarriageActorClass;
	/** 战略大招的车厢相机动画覆盖 */
	UPROPERTY(EditDefaultsOnly, Category = "CameraAnim", meta=(ExcelIgnore))
	TSoftObjectPtr<UUltimateTrainCameraConfig> OverrideCameraAnim;
	
	/** 技能配置公共字段 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Common", meta=(ExcelIgnore))
	FNeonHeroSkillCommonData SkillCommonData = {};
};

// 大招充能器的执行行为
UENUM(Blueprintable)
enum class ENeonUltiChargeAction : uint8
{
	None			= 0 UMETA(DisplayName = "None"), 
	ProgIncreHalf	= 1 UMETA(DisplayName = "充能进度增加50%"), // 充能进度加50%
	ProgIncreFull	= 2 UMETA(DisplayName = "充能进度补满"),	// 充能进度补满
	ChargesAddOne	= 3 UMETA(DisplayName = "充能次数加1"),		// 充能次数加1
	ChargesAddTwo	= 4 UMETA(DisplayName = "充能次数加2"),		// 充能次数加2
	ChargesAddThree = 5 UMETA(DisplayName = "充能次数加3")		// 充能次数加3
};