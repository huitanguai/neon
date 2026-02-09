// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "CommonSessionSubsystem.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystemInterface.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Item/ItemData.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/ItemInteract/BoxContain/BoxContainData.h"
#include "Interaction/Component/NeonInteractionComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Task/TaskComponent.h"
#include "Templates/SharedPointer.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "TableExported/RowStruct/BoxDropRuleConfig_RowStruct.h"
#include "TableExported/RowStruct/DropGroupConfig_RowStruct.h"

#include "AI/NeonAICommon.h"
#include "Base/NeonGameTypes.h"
#include "Player/LyraPlayerController.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "NeonGame/ProtobufMesg/BaseProtobufMsgObject.h"
#include "Chooser.h"
#include "NeonBlueprintFunctionLibrary.generated.h"


enum class EMoveAndRotateMode : uint8;
class UNeonGameUserSettings;
class ANeonTrainBase;
class UNeonShootWeaponInstance;
class UNeonWeaponStateComponent;
struct FProjectileSolution;
class UNeonCameraMode;
class ANeonPlayerCameraManager;
class UFXSystemAsset;
class UFXSystemComponent;
class AAIController;
class FJsonObject;
class UNeonGameVersionInfo;
class ANeonBoxContain;
class APlayerController;
class UInteractActions;

enum class EInteractType : uint8;
//class UBaseProtobufMsgObject;

USTRUCT(BlueprintType)
struct FDecalSpawnParameters
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	TObjectPtr<UMaterialInterface> DecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	FVector DecalSize = FVector(1.0f, 1.0f, 1.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	float DecalFadeScreenSize = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	float DecalFadeStartDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	float DecalFadeDuration = 0.01f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	float LifeSpan = 0.1f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decal")
	bool bUseAttached = true; // 默认使用 SpawnDecalAttached
};

USTRUCT(BlueprintType)
struct FNeonGameVersionInfo
{
	GENERATED_BODY()

	// 数据是否有效 【如果无效，则表示数据配置读取失败】
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool IsDataValid = false;

	// 主版本号
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString MainVersion;

	// 版本分支
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString GameBranch;

	// 版本提交号
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString GameHeadedCommit;

	// 构建类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString BuildType;

	// 构建平台
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TargetPlatform;

	// 流水线版本号
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString PipelineBuildNum;

	// 对应流水线链接
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString PipelineUrl;

	FString ToString() 
	{
		return FString::Printf(TEXT("IsDataValid:%d MainVersion:%s GameBranch:%s GameHeadedCommit:%s BuildType:%s TargetPlatform:%s PipelineBuildNum:%s PipelineUrl:%s"),
			IsDataValid, *MainVersion, *GameBranch, *GameHeadedCommit, *BuildType, *TargetPlatform, *PipelineBuildNum, *PipelineUrl);
	}
};

// 排序实例化结构体数组的事件
DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(bool, FOnNeonSortInstancedStructEvent, const FInstancedStruct&, A, const FInstancedStruct&, B);

/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	
	static bool ReadJson(FString FilePath, TSharedPtr<FJsonObject>& JsonObject);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "判断Player是主端或者standalone或者ListenServer"))
	static bool GetPlayerIsStandaloneOrAutonomousProxy(APawn* Player);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "判断Player是纯DS而非ListenServer"))
	static bool GetPlayerIsPureDSNotAListenServer(APawn* Player);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "在server服务器判断Player是不是Host"))
	static bool GetPlayerIsNotHostAtServer(APawn* Player);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "获取蓝图资产名字"))
	static FString GetBlueprintBaseName(const UObject* Object);

	UFUNCTION(BlueprintCallable, Category = "Neon|Materials",Meta = (ReturnDisplayName = "判断材质球实例的母材是否等于传入的母材"))
	static bool IsParentMaterialMatch(UMaterialInstance* MaterialInstance, UMaterial* TargetParentMaterial);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "判断Player是不是模拟端（主要是处理了ListenSever的情况）"))
	static bool GetPlayerIsSimulate(APawn* Player);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "停止音频事件"))
	static void StopSoundEvent(int32 PlayingID);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "暂停音频事件"))
	static void PauseSoundEvent(int32 PlayingID);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "回复音频事件"))
	static void ResumeSoundEvent(int32 PlayingID);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "播放物理音频事件"))
	static void PlayPhysicsSoundAtLocation(AActor* PlayOwner, 
		const FVector& Location,
		class UAkAudioEvent* AudioEvent,
		const FString& SurfaceName,bool bFirstPerson,UNeonShootWeaponDataAsset* ShootWeaponDataAsset,bool bIsSplit = false);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "播放物理音效"))
	static void PlayPhysicsSoundAtLocationForCharacter(ACharacter* Character,UAkAudioEvent* AudioEvent = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Neon|Monster", Meta = (ReturnDisplayName = "播放怪物物理音效"))
	static void PlayPhysicsSoundAtLocationForMonster(ACharacter* Monster, UAkAudioEvent* AudioEvent);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Monster", Meta = (ReturnDisplayName = "播放动画预览音效"))
	static void PlayPhysicsSoundForAnimationPreview(UAkAudioEvent* AudioEvent);
	
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "AnimationPipeline")
	static FString GetPrefixFromString(const FString& InputString);

	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon", Meta = (ReturnDisplayName = "获取当前武器瞄准Tag"))
	static FGameplayTag GetCurrentWeaponAimingTag(ALyraCharacter* Character, ENeonCharacterState InState);

	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "SetReticleWidgetState"))
	static void SetReticleWidgetState(ALyraCharacter* Character, bool bReticle,EHiddenCrossHairSource HiddenSource);

	static float CallBlueprintFunction_Float(UObject* Target, const FName& FunctionName, float InValue);

	static float GetBlueprintFunction_Float(UObject* Target, const FName& FunctionName);

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float NewValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, UPARAM(ref) float& OutValue);
private:
	static UDecalComponent* SpawnSingleDecal(
		const UObject* WorldContextObject,
		const FDecalSpawnParameters& Parameters,
		UPrimitiveComponent* TargetComponent,
		const FName& BoneName,
		const FVector& Location,
		const FRotator& Rotation);

public:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Utils")
	static void CalculateDecalDir(const UObject* WorldContextObject, const FVector& Location, const FVector& Normal, FVector& CrossDir, FVector& FinalCrossDir);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Utils")
	static FRotator GetDecalCompRotationByIndex(const UObject* WorldContextObject, int32 Index, float RotationZ, const FVector& Location, const FVector& Normal);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils", Meta = (ReturnDisplayName = "生成三面投射贴花"))
	static TArray<UDecalComponent*> SpawnTripleDecals(
		const UObject* WorldContextObject,
		const FDecalSpawnParameters& Parameters,
		UPrimitiveComponent* TargetComponent,
		const FName& BoneName,
		const FVector& Location,
		const FVector& Normal);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Actor")
	static void GetAllMeshComponentsIncludeAttachedActorByClass(AActor* Actor, TArray<UMeshComponent*>& Components);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Utils", Meta = (ToolTip = "获取当前玩家视线方向, 但是不考虑Z轴"))
	static FVector GetPlayerFlatViewDirection(AController* Controller);

	/**
	* 可以在Shipping包中打印日志
	*/
	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContextObject", CallableWithoutWorldContext, Keywords = "log print", AdvancedDisplay = "2"))
	static void PrintStringAdvanced(const UObject* WorldContextObject, const FString& InString = FString(TEXT("Hello")), bool bPrintToScreen = true, bool bPrintToLog = true, bool bEnableInShipping = false, bool bEnableInTest = false, FLinearColor TextColor = FLinearColor(0.0f, 0.66f, 1.0f), float Duration = 2.f, const FName Key = NAME_None);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Utils", Meta = (ToolTip = "获取类的CDO"))
	static UObject* GetClassDefaultObject(UClass* Class);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Utils")
	static FString NeonGetComputerName();

	UFUNCTION(BlueprintCallable, Category = "Neon|Audio")
	static void InitPerspective(AActor* TargetActor);

	UFUNCTION(BlueprintPure, Category = "Utilities", meta = (BlueprintThreadSafe))
	static bool IsValidSoftObject(const TSoftObjectPtr<UObject>& SoftObjectReference);

	UFUNCTION(BlueprintCallable, Category = "Contextual Anim|Utilities", meta = (DisplayName = "GetSectionLength"))
	static float BP_GetSectionLength(const UAnimMontage* Montage, int32 SectionIndex);

	// 能传递FInstancedStruct的定时器函数
	UFUNCTION(BlueprintCallable, meta = (DefaultToSelf = "Object", DisplayName = "Set Timer By Name With Struct"), Category = "Neon|Utils")
	static FTimerHandle BP_SetTimerByNameWithStruct(
		UObject* Object,
		FName FunctionName,
		FInstancedStruct PassStruct,
		float Time,
		bool bLooping,
		float InitialStartDelay = -1.f);
	
	// 排序实例化结构体
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Sort Instanced Struct"), Category = "Neon|Utils")
	static void K2_SortInstancedStruct(UPARAM(ref) TArray<FInstancedStruct>& StructArray, const FOnNeonSortInstancedStructEvent& SortEvent);

	// 获取本地玩家控制器
	UFUNCTION(BlueprintPure, Category = "Neon|Utils")
	static APlayerController* GetLocalPlayerController(const UObject* WorldContextObject);

	// 是不是DS模式通过Actor
	UFUNCTION(BlueprintPure, Category = "Neon|Utils")
	static bool IsDedicatedServerByObject(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintCallable, Category = "Actor", meta = (ComponentClass = "/Script/Engine.ActorComponent", DeterminesOutputType = "ComponentClass"))
	static UActorComponent* GetComponentByTag(AActor* Actor, TSubclassOf<UActorComponent> ComponentClass, FName Tag, bool bIncludeFromChildActors = true);
	
	//通过UID获取当前的本地玩家
	UFUNCTION(BlueprintCallable)
	static ALyraCharacter* GetCharacterByPlayerUID(UObject* WorldContext,const int64& PlayerUID);
	
	UFUNCTION(BlueprintCallable, Category = "Actor")
	static void SetActorInstigator(AActor* TargetActor,APawn* NewInstigator);

	//通过UID判断是否为本地玩家
	UFUNCTION(BlueprintCallable)
	static bool IsLocalPlayerByUID(UObject* WorldContext,const int64& PlayerUID);

#pragma region HeroSkill
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|HeroSkill", meta=(WorldContext="WorldContextObject"))
	static ANeonTrainBase* GetTrainActor(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|HeroSkill")
	static int32 GetPlayerIndex(APlayerController* InPlayerController);

	/** 获取缓存于RespawnComp的技能ID */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|HeroSkill")
	static int32 GetHeroSkillIDFromPC(APlayerController* PlayerController, ENeonHeroSkillType InSkillType);

	/** 获取局外服务传入的技能ID */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|HeroSkill")
	static int32 GetHeroSkillIDFromPS(ALyraPlayerState* LyraPS, ENeonHeroSkillType InSkillType);

	// 计算几何中心点
	UFUNCTION(BlueprintCallable, Category = "Neon|HeroSkill")
	static FVector CalculateCentroid(const TArray<FVector>& Points);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Skill")
	static FVector GetAIPawnCenterPoint(AActor* Target);
	
	// 获取指定半径内的随机受击点
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Skill",meta = (AutoCreateRefTerm = IgnoreActors))
	static bool CalculateRandomImpactPoint(UWorld* World, const FHitResult& InHitResult, float RandomRadius, FVector& OutImpartPoint,const TArray<AActor*>& IgnoreActors);
#pragma endregion

#pragma region CE临时
	UFUNCTION(BlueprintCallable, Category = "Neon|CETemp", Meta = (ReturnDisplayName = "添加CE临时奖励武器到插槽"))
	static void AddWardWeaponToPlayer(ALyraCharacter* PlayerCharacter, int32 SlotIndex);
#pragma endregion
	
#pragma region NeonWeapon
	//子弹射线检测通道获取	
	static ECollisionChannel DetermineBulletCollisionChannel(FCollisionQueryParams& TraceParams, bool bIsSimulated,bool bIsMulti = false);
	// 获取子弹射线检测通道
	UFUNCTION(BlueprintCallable)
	static ECollisionChannel GetBulletCollisionChannel(bool bIsMulti=false);
	//远程武器MultiTrace
	static void NeonShootWeaponMultiTrace(UObject* WorldContext, const FVector& StartTrace, const FVector& EndTrace,
	                                      float SweepRadius, bool bIsSimulated, TArray<FHitResult>& OutHitResults,
	                                      TArray<TWeakObjectPtr<const AActor>>& IgnoreActors);
	//远程武器SingleTrace
	static bool NeonShootWeaponSingleTrace(UObject* WorldContext, const FVector& StartTrace, const FVector& EndTrace,
	                                       float SweepRadius, bool bIsSimulated, FHitResult& HitResult,
	                                       TArray<TWeakObjectPtr<const AActor>>& IgnoreActors);
	//扇形范围击中位置获取
	static void GetRandomEnemiesInSector(UWorld* World,ANeonCharacterBase* Character,FVector WeaponForward,float SectorHalfAngleDeg, float SectorRadius, int32 NumToSelect,FVector StartPos, TArray<FVector>& OutHitVectors);
	
	//检测是否在扇形范围内
	static bool IsActorInSector(const FVector& Origin, const FVector& Forward, const FVector& Target, float SectorHalfAngleDeg);


	//武器Channel Overlap any Test
	static bool NeonOverlapAnyByWeaponTraceChannel(UObject* WorldContext, const FVector& OverlapLocation, const FCollisionShape& OverlapShape,
	                                               const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors);

	static void NeonOverlapMultiByObjectType(UObject* WorldContext, TArray<FOverlapResult>& OutOverlapResults,
	                                            const FVector& OverlapLocation, const FCollisionShape& OverlapShape,
	                                            const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors, TEnumAsByte<ECollisionChannel> ObjectType);
	
	static void NeonShootWeaponOverlapMultiByChannel(
		UObject* WorldContext,
		TArray<FOverlapResult>& OutOverlapResults,
		const FVector& OverlapLocation,
		const FCollisionShape& OverlapShape,
		const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors
	);

	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static UAnimMontage* EvaluateAnimationFromWeaponMontageFilter(const UChooserTable* InAnimationChooser, FNeonWeaponMontageInFilter& InHitFilter, FNeonWeaponMontageOutFilter& InOutFilter);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static UAnimMontage* EvalAnimFromSwitchWeaponMontageFilter(const UChooserTable* InAnimationChooser, FNeonSwitchWeaponMontageInFilter& InHitFilter, FNeonWeaponMontageOutFilter& InOutFilter);

	UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject", UnsafeDuringActorConstruction = "true"))
	static UFXSystemComponent* SpawnNiagaraFXAtLocation(const UObject* WorldContextObject,
	                                                    UFXSystemAsset* FXSystemAsset, FVector Location,
	                                                    FRotator Rotation = FRotator::ZeroRotator,
	                                                    FVector Scale = FVector(1.f), bool bAutoDestroy = true);
	UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject", UnsafeDuringActorConstruction = "true"))
	static UFXSystemComponent* SpawnNiagaraFXAttached(UFXSystemAsset* FXSystemAsset,
	                                                  USceneComponent* AttachToComponent, FName AttachPointName,
	                                                  FVector Location = FVector::ZeroVector,
	                                                  FRotator Rotation = FRotator::ZeroRotator,
	                                                  EAttachLocation::Type LocationType =
		                                                  EAttachLocation::Type::KeepRelativeOffset,
	                                                  bool bAutoDestroy = true);

	//远程武器HitNotify
	static void NeonShootWeaponHitNotify(UNeonWeaponStateComponent* WeaponStateComponent,UNeonShootWeaponInstance* WeaponInstance,AActor* HitActor);
	
	//回收粒子特效 没用DelayTime会立马回收特效 Delay会先Deactivate 走Nigara淡出的过度效果
	UFUNCTION(BlueprintCallable)
	static void ReleaseNiagaraToPool(UFXSystemComponent* FX,float DelayTime = 0.f);

	/* 生成并自动回收的附加特效
	 * @param FXAsset 特效资产
	 * @param AttachMesh 要附加到的网格体
	 * @param SocketName 附加点名称
	 * @param LifeTime 特效生命周期
	 * @param DelayReleaseTime 特效生命周期
	 * @param Location 可选的位置偏移
	 * @param Rotation 可选的旋转偏移
	 * @param LocationRule 可选的附加规则
	 * @return 生成的特效组件
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|VFX")
	static UFXSystemComponent* SpawnAttachAutoReleaseFX(
		UFXSystemAsset* FXAsset,
		USceneComponent* AttachMesh,
		FName SocketName,
		float LifeTime,
		float DelayReleaseTime = 0.f,
		FVector Location = FVector::ZeroVector,
		FRotator Rotation = FRotator::ZeroRotator,
		EAttachLocation::Type LocationRule = EAttachLocation::KeepRelativeOffset);

	UFUNCTION(BlueprintCallable, Category = "Neon|VFX")
	static UFXSystemComponent* SpawnLocationAutoReleaseFX(
		const UObject* WorldContextObject,
		UFXSystemAsset* FXAsset,
		const FVector& Location,
		const FRotator& Rotation,
		float LifeTime,
		float DelayReleaseTime = 0.f,
		const FVector& Scale =  FVector(1.0f, 1.0f, 1.0f) 
	);

	static bool CheckGASpecIsActiveByAssetTag(UAbilitySystemComponent* ASC,const FGameplayTag& AssetTag,UObject* SourceObject);

	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static TArray<int32> GetCurrentActiveWeaponBulletItemIDList(ALyraCharacter* TargetCharacter);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static USkeletalMeshComponent* GetCurrentMainHandActiveEquipmentSkeletalMesh(ALyraCharacter* TargetCharacter);

	static TMap<int32, int32> GetAllBulletBoxItemID(UObject* WorldContext);

	static void GetCurrentMagazineItemIDExtraAdd(UObject* WorldContext,int32 ItemID,float& BulletLevelDamageMultiplier,int32& AttackLevelAdd);
	
	static FString PrintLyraCharacterASCGameplayTags(ALyraCharacter* Character,const ULyraGameplayAbility* GA,const FGameplayTagContainer* ActivationRequired = nullptr,const FGameplayTagContainer* ActivationBlocked = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Neon|Item|Weapon")
	static int32 GetItemMaxDurability(int32 ItemID);

	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static float GetCurveVectorLength(UCurveVector* CurveVector,int AxisIndex = 0);

	static void CalculateTransformAtTargetRotation(const FVector& PivotPoint, const FVector& SetupLocation, const FRotator& SetupRotation, const FRotator& TargetRotation, FVector& NewLocation, FRotator& NewRotation);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Weapon")
	static bool CheckIsPivotalRotationMode4GameplayTag(ANeonCharacterBase* TargetCharacter);

	static void GlobalPlaySound(const UObject* WorldContextObject, int32 EventID, AActor* TargetActor);
#pragma endregion


#pragma region [NeonMath]
public:
	// Remaps the angle from the [175, 180] range to [-185, -180]. Used to
	// make the character rotate counterclockwise during a 180 degree turn.
	template <typename ValueType>
	static constexpr float RemapAngleForCounterClockwiseRotation(ValueType Angle);

	template <typename ValueType>
	static ValueType Damp(const ValueType& Current, const ValueType& Target, float DeltaTime, float Smoothing);

	template <typename ValueType>
	static ValueType ExponentialDecay(const ValueType& Current, const ValueType& Target, float DeltaTime, float Lambda);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Value"))
	static float Clamp01(float Value);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Value"))
	static float LerpClamped(float From, float To, float Alpha);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Angle"))
	static float LerpAngle(float From, float To, float Alpha);

	UFUNCTION(BlueprintPure, Category = "Neon|Math",
		Meta = (AutoCreateRefTerm = "From, To", ReturnDisplayName = "Rotator"))
	static FRotator LerpRotator(const FRotator& From, const FRotator& To, float Alpha);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Interpolation Ammount"))
	static float Damp(float DeltaTime, float Smoothing);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Interpolation Ammount"))
	static float ExponentialDecay(float DeltaTime, float Lambda);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Angle"))
	static float DampAngle(float Current, float Target, float DeltaTime, float Smoothing);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Angle"))
	static float ExponentialDecayAngle(float Current, float Target, float DeltaTime, float Lambda);

	UFUNCTION(BlueprintPure, Category = "Neon|Math",
		Meta = (AutoCreateRefTerm = "Current, Target", ReturnDisplayName = "Rotator"))
	static FRotator DampRotator(const FRotator& Current, const FRotator& Target, float DeltaTime, float Smoothing);

	UFUNCTION(BlueprintPure, Category = "Neon|Math",
		Meta = (AutoCreateRefTerm = "Current, Target", ReturnDisplayName = "Rotator"))
	static FRotator ExponentialDecayRotator(const FRotator& Current, const FRotator& Target, float DeltaTime,
	                                        float Lambda);

	UFUNCTION(BlueprintPure, Category = "Neon|Math", Meta = (ReturnDisplayName = "Angle"))
	static float InterpolateAngleConstant(float Current, float Target, float DeltaTime, float InterpolationSpeed);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector",
		Meta = (AutoCreateRefTerm = "Vector", ReturnDisplayName = "Vector"))
	static FVector ClampMagnitude01(const FVector& Vector);

	static FVector3f ClampMagnitude01(const FVector3f& Vector);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", DisplayName = "Clamp Magnitude 01 2D",
		Meta = (AutoCreateRefTerm = "Vector", ReturnDisplayName = "Vector"))
	static FVector2D ClampMagnitude012D(const FVector2D& Vector);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", Meta = (ReturnDisplayName = "Direction"))
	static FVector2D RadianToDirection(float Radian);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", Meta = (ReturnDisplayName = "Direction"))
	static FVector RadianToDirectionXY(float Radian);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", Meta = (ReturnDisplayName = "Direction"))
	static FVector2D AngleToDirection(float Angle);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", Meta = (ReturnDisplayName = "Direction"))
	static FVector AngleToDirectionXY(float Angle);

	UFUNCTION(BlueprintPure)
	static FString GetActorName(const AActor* actor);

	UFUNCTION(BlueprintPure)
	static bool SaveStringToFile(const FString& Path, const FString& data);

	UFUNCTION(BlueprintPure)
	static FString LoadFileToString(const FString& path);

	/** NetMode equal NM_Client or NM_Standalone */
	UFUNCTION(BlueprintPure)
	static bool ActorInClient(const AActor* actor); 

	/** NetMode equal NM_Client */
	UFUNCTION(BlueprintPure)
	static bool ActorIsNetModeClient(const AActor* Actor);

	/** Run in NM_Client or NM_Standalone*/
	UFUNCTION(BlueprintPure)
	static bool IsClientOrStandalone(const UObject* WorldContextObject);

	/** Run in NM_Client */
	UFUNCTION(BlueprintPure)
	static bool IsClient(const UObject* WorldContextObject);

	/** Run in NM_DedicatedServer or NM_Standalone*/
	UFUNCTION(BlueprintPure)
	static bool IsDedicatedServerOrStandalone(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure)
	static TArray<ALyraPlayerController*> FindAllPCList(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure)
	static  bool IsShipping();

	UFUNCTION(BlueprintPure)
	static  bool IsTest();

	UFUNCTION(BlueprintPure)
	static  bool IsEditor(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable)
	static ANeonItemInteract* CreateItemInteractByID(UObject* WorldContextObject, int32 ItemID, FTransform Transform);

	UFUNCTION(BlueprintCallable)
	static ANeonBoxContain* CreateBoxContainByID(UObject* WorldContextObject, int32 ConfigID, FTransform Transform, AActor* Owner = nullptr );

	UFUNCTION(BlueprintCallable)
	static FString TimeToString(float InSeconds);

	UFUNCTION(BlueprintCallable)
	static void InteractionToASEvent(const UObject* WorldContextObject, int32 ActorId, FString DoneEvent);

	UFUNCTION(BlueprintCallable)
	static  bool IsPointInPolygon(const FVector2D& TestPoint, const TArray<FVector2D>& PolygonPoints);

	UFUNCTION(BlueprintCallable)
	static  void UObjectBeginDestroy(UObject* obj);

	UFUNCTION(BlueprintPure)
	static UTaskComponent* GetTaskComponent(AActor* actor);

	UFUNCTION(BlueprintPure)
	static FLinearColor FromSRGBColor(FColor Color);

	UFUNCTION(BlueprintCallable)
	static bool TraceLine(UWorld* World, struct FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const AActor* IgnoredActor);

	UFUNCTION(BlueprintCallable)
	static FKey GetKey(FKeyEvent InKeyEvent);

	UFUNCTION(BlueprintCallable)
	static UNeonBackpackComponent* GetBagComponent(AActor* actor);

	UFUNCTION(BlueprintCallable)
	static void SetConsoleVariableBoolForce(const FString& name, bool value);

	UFUNCTION(BlueprintCallable)
	static void ResetConsoleVariableToScalability(const FString& name, bool value);

	UFUNCTION(BlueprintCallable)
	static UCommonSessionSubsystem* GetCommonSessionSubsystem(UGameInstance* GameInstance);

	UFUNCTION(BlueprintCallable)
	static UStaticMeshComponent* AddSTMeshToSocket(USkeletalMeshComponent* ParentSkeletalMesh, FString SocketName, int32 ItemId, FName Name);

	UFUNCTION(BlueprintCallable)
	static USkeletalMeshComponent* AddSKMeshToSocket(USkeletalMeshComponent* ParentSkeletalMesh, FString SocketName, FString meshPath, FName Name);

	UFUNCTION(BlueprintCallable)
	static UStaticMeshComponent* SetTaskBagComponent(ACharacter* actor, FString SocketName, FString meshPath);

	UFUNCTION(BlueprintCallable)
	static UUserWidget* ASCreateWidget(UObject* WorldContextObject, FString Path, APlayerController* OwningPlayer);

	UFUNCTION(BlueprintCallable)
	static bool UObjectIsValid(UObject* Object);
	
	UFUNCTION(BlueprintCallable)
	static void SetUseSoftwareCursorWidgets(UObject* WorldContextObject,const bool bUserSoftwareCursor);
	
	UFUNCTION(BlueprintCallable)
	static UUserWidget* GetSoftwareCursorWidget(UObject* WorldContextObject,const EMouseCursor::Type InCursorType);

	UFUNCTION(BlueprintCallable)
	static void AddTagToInputMode(const ULocalPlayer* LocalPlayer, const TArray<FGameplayTag>& Tags, const FModifyContextOptions& Options);

	UFUNCTION(BlueprintCallable)
	static void RemoveTagFromInputMode(const ULocalPlayer* LocalPlayer, const TArray<FGameplayTag>& Tags, const FModifyContextOptions& Options);

	UFUNCTION(BlueprintCallable, Meta = (WorldContext = "WorldContextObject"))
	static UNeonInteractionComponent* GetInteractionComponent(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable)
	static FGameplayTag RequestGameplayTag(const FName& TagName, bool ErrorIfNotFound);

	UFUNCTION(BlueprintCallable)
	static FRotator FindLookAtRotation(FVector FromLocation, FVector ToLocation);

	UFUNCTION(BlueprintCallable)
	static void PlayMontageAndWaitActivate(UAbilityTask_PlayMontageAndWait* MyObj);

	UFUNCTION(BlueprintCallable)
	static class UNeonAbilityTask_PlayMontageWaitForEvent* PlayMontageAndWaitForEvent(UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay, FGameplayTagContainer EventTags);

	UFUNCTION(BlueprintCallable)
	static class UNeonAbilityTask_RotateAndMoveTo* RotateAndMoveTo(UGameplayAbility* OwningAbility, 
		FVector TargetLocation, 
		EMoveAndRotateMode RotationMode, 
		FRotator FixedRotation,
		float Duration = 0.5f, 
		float CompletionRange = 50.f,
		float RotationSpeed = 10.f,
		UCurveVector* MovementCurve = nullptr);
	
	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector",
		Meta = (AutoCreateRefTerm = "Direction", ReturnDisplayName = "Angle"))
	static double DirectionToAngle(const FVector2D& Direction);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector",
		Meta = (AutoCreateRefTerm = "Direction", ReturnDisplayName = "Angle"))
	static double DirectionToAngleXY(const FVector& Direction);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector",
		Meta = (AutoCreateRefTerm = "Vector", ReturnDisplayName = "Vector"))
	static FVector PerpendicularClockwiseXY(const FVector& Vector);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector",
		Meta = (AutoCreateRefTerm = "Vector", ReturnDisplayName = "Vector"))
	static FVector PerpendicularCounterClockwiseXY(const FVector& Vector);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", DisplayName = "Angle Between (Skip Normalization)",
		Meta = (AutoCreateRefTerm = "From, To", ReturnDisplayName = "Angle"))
	static double AngleBetweenSkipNormalization(const FVector& From, const FVector& To);

	UFUNCTION(BlueprintPure, Category = "Neon|Math|Vector", DisplayName = "Slerp (Skip Normalization)",
		Meta = (AutoCreateRefTerm = "From, To", ReturnDisplayName = "Direction"))
	static FVector SlerpSkipNormalization(const FVector& From, const FVector& To, float Alpha);

	// Calculates the projection location and direction of the perpendicular to AC through B.
	UFUNCTION(BlueprintCallable, Category = "Neon|Math|Input",
		Meta = (AutoCreateRefTerm = "ALocation, BLocation, CLocation", ExpandBoolAsExecs = "ReturnValue"))
	static bool TryCalculatePoleVector(const FVector& ALocation, const FVector& BLocation, const FVector& CLocation,
	                                   FVector& ProjectionLocation, FVector& Direction);
	
	template<typename T, typename PredicateType>
	static void GetTopN(const TArray<T>& InArr, int32 N, TArray<T>& OutResults, PredicateType Predicate);

	template<typename T>
	static void GetTopN(const TArray<T>& InArr, int32 N, TArray<T>& OutResults);

	static FVector RandomPointInCircle(float Radius);

	UFUNCTION(BlueprintCallable, Category="Neon|Math|Sorting")
	static void SortActorsByAngleToActor(const AActor* ReferenceActor, UPARAM(ref) TArray<AActor*>& ActorsArray);
#pragma endregion[NeonMath]

#pragma region Camera
	UFUNCTION(BlueprintPure, Category = "Neon|Camera", Meta = (WorldContext = "WorldContextObject"))
	static ANeonPlayerCameraManager* GetNeonPlayerCameraManager(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Neon|Camera")
	static ANeonPlayerCameraManager* GetNeonPlayerCameraManagerFromController(const APlayerController* PC);

	UFUNCTION(BlueprintPure, Category = "Neon|Camera")
	static ANeonPlayerCameraManager* GetNeonPlayerCameraManagerFromPawn(const APawn* Pawn);

	/** 
	 * 通过摄像机类型和目标Actor获取或创建摄像机实例
	 * @param WorldContextObject - World上下文
	 * @param CameraModeClass - 要获取的摄像机模式类
	 * @param ViewTarget - 摄像机观察的目标
	 * @return 返回摄像机模式实例，如果创建失败返回nullptr
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Camera", 
		Meta = (WorldContext = "WorldContextObject", DisplayName = "Get Or Create Camera Mode Instance"))
	static UNeonCameraMode* GetOrCreateCameraModeInstance(
		const UObject* WorldContextObject,
		TSubclassOf<UNeonCameraMode> CameraModeClass,
		AActor* ViewTarget);
#pragma endregion

#pragma region CollisionTest
	/** 
	 * 尝试找到一个无碰撞的生成位置
	 * @param World - 当前世界
	 * @param TestTransform - 要测试的初始变换
	 * @param CollisionShape - 用于碰撞检测的形状
	 * @param MaxAdjustRadius - 最大调整半径
	 * @param bDrawDebug - 是否绘制调试信息
	 * @return 如果找到合适位置返回true，并在TestTransform中更新位置
	*/
	static bool FindSafeSpawnLocation(
		UWorld* World,
		FTransform& TestTransform,
		const FCollisionShape& CollisionShape,
		float MaxAdjustRadius = 100.f);

	UFUNCTION(BlueprintCallable, Category = "Neon|CollisionTest", meta = (WorldContext = "WorldContextObject"))
	static bool FindSafeSphereSpawnLocation(
		const UObject* WorldContextObject,
		UPARAM(ref) FTransform& TestTransform,
		float SphereRadius,
		float MaxAdjustRadius = 100.f);

	/** 
	 * 检查位置是否被阻挡
	*/
	static bool IsLocationBlocked(
		UWorld* World,
		const FVector& Location,
		const FCollisionShape& CollisionShape);
#pragma endregion

#pragma region Gameplay
	/**
	 * 获取玩法难度信息
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Gameplay", Meta = (WorldContext = "WorldContextObject", DisplayName = "Get Game Difficulty Level"))
	static EGameDifficultyLevel GetGameDifficultyLevel(const UObject* WorldContextObject);

	/**
	 * 获取版本信息
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|GameVersionInfo")
	static FNeonGameVersionInfo GetGameVersionInfo();
	
	UFUNCTION(BlueprintCallable, Category = "Neon|GameUserSettings")
	static UNeonGameUserSettings* GetGameUserSettings();
#pragma endregion

#pragma region Task
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Task")
	static AActor* FindNearestActor(FVector Origin, const TArray<AActor*>& ActorsToCheck, float& Distance);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Task")
	static class ALevelInstance* GetActorOuterLevelInstance(const AActor* InActor);

	UFUNCTION(BlueprintPure)
	static class UNeonTaskComponent* GetNeonTaskComponent(AActor* InActor);
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Task")
	static TArray<AActor*> GetActorsOfClassInSameLevel(AActor* SourceActor,TSubclassOf<AActor> ActorClass,bool bIncludeSource = false);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|Task")
	static int32 AToI(FString InString);
#pragma endregion

#pragma region DataRegistrySubsystem
	// 读取局内道具表
	UFUNCTION(BlueprintCallable)
	static bool GetFItemDataByItemID(int32 ItemID, FItemData &ItemData);

	static const FItemData* GetFItemDataByItemID(int32 ItemID);

	// 读取局局外道具表
	UFUNCTION(BlueprintCallable)
	static bool GetFItemConfigByItemID(int32 ItemID, FTableCfg_Item& ItemData);

	static const FTableCfg_Item* GetFItemConfigByItemID(int32 ItemID);
	
	// 读取武器数据资产
	UFUNCTION(BlueprintCallable)
	static UNeonWeaponDataAsset* GetNeonWeaponDataAssetByItemID(int32 ItemID);

	/** 获取ItemID指定位的值
	 * Param: IndexFromLeft, 左起位序, 从0开始
	 * Param: ItemID总位数, 默认8位
	*/
	UFUNCTION(BlueprintCallable)
	static int32 GetDigitFromItemID(int32 ItemID, int32 IndexFromLeft, int32 TotalDigits=8);

	// 读取宝箱容器配置表
	UFUNCTION(BlueprintCallable)
	static bool GetFBoxContainDataByID(int32 ConfigID, FBoxContainData& ItemData);

	static const FBoxContainData* GetFBoxContainDataByID(int32 ConfigID);

	// 读取掉落组配置表
	UFUNCTION(BlueprintCallable)
	static bool GetFDropGroupConfigByID(int32 ConfigID, FDropGroupConfig& DropGroupConfig);

	static const FDropGroupConfig* GetFDropGroupConfigByID(int32 ConfigID);

	// 读取宝箱掉落规则表
	UFUNCTION(BlueprintCallable)
	static bool GetFBoxDropRuleConfigByID(int32 ConfigID, FBoxDropRuleConfig& ItemData);

	static const FBoxDropRuleConfig* GetFBoxDropRuleConfigByID(int32 ConfigID);

#pragma endregion
	
#pragma region Item
	UFUNCTION(BlueprintCallable)
	static UInteractActions* GetInteractActions(const UObject* WorldContextObject, int32 ActionID);
#pragma endregion

#pragma region Ability
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Try Active Sprint")
	static void TryActiveSprint(AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Sprint Stop Cur Active Montage")
	static void SprintStopCurActiveMontage(AActor* Actor, float InBlendOutTime = -1.f, bool bInterrupt = true);

	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Movement Stop Desired Active Montage")
	static void MovementStopDesiredActiveMontage(AActor* Actor, UAnimSequenceBase* InAnimSequence, float InBlendOutTime = -1.f, bool bInterrupt = true);

	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static void TryActiveInteract(AActor* Actor, FGameplayTag TriggerTag, EInteractType InteractType, int32 ConfigID, int64 InteractItemIndex, int32 InteractAbilityID);

	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static const UGameplayAbility* FindInteractAbilityCDOByAssetTag(AActor* Actor, FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static bool CustomCheckAbilityTagsBlocked(AActor* Actor, FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static void CancelAbilitiesByWithTag(AActor* Actor, FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static void CancelAbilitiesByWithoutTag(AActor* Actor, FGameplayTag Tag);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	static void TryActiveWater(AActor* Actor, FGameplayTag TriggerTag, FGameplayAbilityTargetData_Water TargetData_Water);
#pragma endregion

#pragma region Collision
	UFUNCTION(BlueprintCallable)
	static ECollisionChannel ObjectTypeConvertToChannel(TEnumAsByte<EObjectTypeQuery> ObjectTypes);

#pragma endregion

#pragma region Projectile
	/**
	 * Calculate the solution of a projectile parabola with several constraints
	 * @param ProjectileSolution The reference solution struct
	 * @param StartLocation 
	 * @param TargetLocation 
	 * @param HorizontalVelocity Fixed horizontal velocity
	 * @param MaxHeight Height Constraint
	 * @param MinLaunchAngle Min angle constraint
	 * @param MaxLaunchAngle Max angle constraint
	 * @param MinGravityAllowed Gravity Constraint
	 * @param AngleTolerance Used when finding the proper angle
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon")
	static void CalculateProjectileSolution(FProjectileSolution& ProjectileSolution,
			const FProjectileCalculationParams& Params);

	UFUNCTION(BlueprintCallable, Category = "Neon")
	static float CalculateProjectileSpeed(
		const FVector& StartLocation,
		const FVector& TargetLocation,
		float FixedLaunchAngleDegrees,
		float Gravity = 980.f
	);
UFUNCTION(BlueprintCallable, Category = "Neon")
	static bool CalculateProjectileAngle(
		const FVector& StartLocation,
		const FVector& TargetLocation,
		float ProjectileSpeed,
		bool bUseHighAngle,
		float& OutLaunchAngleDegrees,
		float Gravity);
#pragma endregion

#pragma region Character
	// 是否是玩家
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Is Player")
	static bool IsPlayer(AActor* Actor);

	// 是否是怪物
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Is Monster AI")
	static bool IsMonster(AActor* Actor);

	// 是否是玩家机器人
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Is Bot")
	static bool IsBot(AActor* Actor);

	//是否是队友AI
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Is Bot")
	static bool IsFriendlyAI(AActor* Actor);

	// 是否是玩家诱饵
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Is Player Bait")
	static bool IsBait(AActor* Actor);

	// 获取稳定的 Actor Bounds（不随姿态帧变化）
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Get Stable Actor Bounds")
	static void GetStableActorBounds(const AActor* Actor, FVector& OutBoxExtent);

	// 是否持枪瞄准
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Get Is Holding Gun")
	static bool GetIsGunAiming(ALyraCharacter* LyraCharacter);

	//获取角色脚底位置
	UFUNCTION(BlueprintCallable, Category = "Neon|Character", DisplayName = "Get Is Holding Gun")
	static FVector GetTargetFootLocation(const AActor* TargetActor);
#pragma endregion

#pragma region DS
	UFUNCTION(BlueprintCallable, Category = "Neon|DS")
	static void LaunchDS();

	UFUNCTION(BlueprintCallable, Category = "Neon|DS")
	static void LaunchDSBy(const FString& InExePath, const FString& InParams);

	UFUNCTION(BlueprintCallable, Category = "Neon|DS", meta = (WorldContext = "WorldContextObject"))
	static void ClientTravel(const UObject* WorldContextObject, const FString& URL, enum ETravelType TravelType);

	UFUNCTION(BlueprintCallable, Category = "Neon|DS")
	static FString GetLocalIP();
#pragma endregion

	UFUNCTION(BlueprintCallable, Category = "Neon|MsgObject")
	static FString MsgObjectToString(UBaseProtobufMsgObject* InObject);

	static FString MsgToString(const google::protobuf::Message* const InMesg);

	UFUNCTION(BlueprintPure, Category = "Neon | BuildInfo")
	static FString GetCurrentBuildConfiguration();

#pragma region Log
	UFUNCTION(BlueprintPure, Category = "Neon|Log")
	static FString GetClientLogFullPath();
#pragma endregion

#pragma region Team
	// 获取阵营ID函数
	UFUNCTION(BlueprintCallable, Category = "Neon|Team")
	static int32 GetTeamIDFromObject(const UObject* SrcObject);

#pragma endregion

#pragma region Respawn
	/**
	 * 在指定位置周围寻找可行走地面点
	 * @param SelectTarget 选中的目标
	 * @param CenterLocation 搜索区域的中心点(例如队友位置)
	 * @param SearchRadius 在地面锚点周围的搜索半径
	 * @param MaxAttempts 随机搜索的最大尝试次数
	 * @param OutRespawnLocation [out] 如果成功, 返回找到的复活点位置
	 * 
	 * @return 如果成功找到一个有效的位置,则返回true
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Respawn", meta=(WorldContext="WorldContextObject"))
	static bool FindRandomGroundLocationNearPoint(const UObject* WorldContextObject, const AActor* SelectTarget, FVector CenterLocation, float SearchRadius, int32 MaxAttempts, FVector& OutRespawnLocation);

	/** 检查出生点所在位置的地板是否已加载 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Respawn", meta = (WorldContext = "WorldContextObject"))
	static bool CheckGroundIsLoaded(const UObject* WorldContextObject, const FVector& SpawnPoint);

#pragma endregion Respawn

	template <typename InputFilterType, typename OutputFilterType, typename ReturnType>
	static ReturnType* EvaluateFromHitFilterGeneric(const UChooserTable* InAnimationChooser, InputFilterType& InHitFilter, OutputFilterType& InOutFilter);

};

template <typename ValueType>
ValueType UNeonBlueprintFunctionLibrary::Damp(const ValueType& Current, const ValueType& Target, const float DeltaTime,
											  const float Smoothing)
{
	return Smoothing > 0.0f
			   ? FMath::Lerp(Current, Target, Damp(DeltaTime, Smoothing))
			   : Target;
}

template <typename ValueType>
constexpr float UNeonBlueprintFunctionLibrary::RemapAngleForCounterClockwiseRotation(const ValueType Angle)
{
	if (Angle > 180.0f - 5.0f)
	{
		return Angle - 360.0f;
	}

	return Angle;
}

template <typename ValueType>
ValueType UNeonBlueprintFunctionLibrary::ExponentialDecay(const ValueType& Current, const ValueType& Target,
														  const float DeltaTime, const float Lambda)
{
	return Lambda > 0.0f
			   ? FMath::Lerp(Current, Target, ExponentialDecay(DeltaTime, Lambda))
			   : Target;
}

/**
 * Get top N (biggest) element based on the predicate
 * 
 * @param InArr 
 * @param N 
 * @param OutResults 
 * @param Predicate A binary predicate object, applied to the projection, used to specify if one element should precede another.
 */
template<typename T, typename PredicateType>
void UNeonBlueprintFunctionLibrary::GetTopN(const TArray<T>& InArr, int32 N, TArray<T>& OutResults, PredicateType Predicate)
{
	OutResults.Empty();
	if (N <= 0 || InArr.Num() == 0) return;

	if (InArr.Num() <= N)
	{
		OutResults = InArr;
		OutResults.Sort(Predicate);
		return;
	}
	
	TArray<T> Heap;
	Heap.Reserve(N);

	for (const T& Elem : InArr)
	{
		if (Heap.Num() < N)
		{
			Heap.Add(Elem);
			if (Heap.Num() == N)
			{
				Algo::Heapify(Heap, Predicate);
			}
		}
		else if (Predicate(Elem, Heap[0]))
		{
			Heap[0] = Elem;
			AlgoImpl::HeapSiftDown(Heap.GetData(), 0, Heap.Num(), FIdentityFunctor(), Predicate);
		}
	}

	// Whether to sort the array?
	OutResults = Heap;
}

template<typename T>
void UNeonBlueprintFunctionLibrary::GetTopN(const TArray<T>& InArr, int32 N, TArray<T>& OutResults)
{
	GetTopN(InArr, N, OutResults, TLess<>());
}

template <typename InputFilterType, typename OutputFilterType, typename ReturnType>
ReturnType* UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric(const UChooserTable* InAnimationChooser, InputFilterType& InHitFilter, OutputFilterType& InOutFilter)
{
	if (!InAnimationChooser)
	{
		return nullptr;
	}

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InHitFilter);
	EvaluationContext.AddStructParam(InOutFilter);

	UObject* Result = nullptr;

	UChooserTable::EvaluateChooser(EvaluationContext, InAnimationChooser,
	                               FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
	                               {
		                               if (InResult && InResult->IsA(ReturnType::StaticClass()))
		                               {
			                               Result = InResult;
			                               return FObjectChooserBase::EIteratorStatus::Stop;
		                               }
		                               return FObjectChooserBase::EIteratorStatus::Continue;
	                               }));

	return Cast<ReturnType>(Result);
}
