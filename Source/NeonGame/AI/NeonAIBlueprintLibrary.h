// AI模块中对蓝图库进行扩展，便于在蓝图中实现一些相关逻辑

#pragma once
#include "CoreMinimal.h"
#include "ConvexVolume.h"
#include "GameplayEffectTypes.h"
#include "NeonAIConfigAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "AI/NeonAICommon.h"
#include "Data/NeonAIAnimConfigDataAsset.h"
#include "GameFramework/Character.h"
#include "NeonAIBlueprintLibrary.generated.h"

class APlayerCameraManager;
struct FProjectileAimClampParams;
class UAIPerceptionComponent;
struct FNeonAIInjuredConditionQueryDefinition;
struct FNeonAILimbInjuredCheckData;
struct FNeonAIConditionQueryDefinition;
class ACharacter;
struct FNeonAIBehaviorDelayMessage;
struct FNeonAIBehaviorMessage;
class UNeonAIBehaviorStateComponent;
class ANeonAICharacter;
class ULyraAbilitySystemComponent;
class AAIController;
struct FConvexVolume;
class UNavigationSystemV1;
class UNavigationPath;


/**
 * Game-specific blueprint library
 * Most games will need to implement one or more blueprint function libraries to expose their native code to blueprints
 */
UCLASS()
class NEONGAME_API UNeonAIBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_UCLASS_BODY()

public:
	/** Returns true if this is being run from an editor preview */
	UFUNCTION(BlueprintPure, Category = Loading)
	static bool IsInEditor();

	//Returns the project version set in the 'Project Settings' > 'Description' section of the editor
	UFUNCTION(BlueprintPure, Category = "Project")
	static FString GetProjectVersion();

	UFUNCTION(BlueprintCallable)
	static bool IsAIValid(AActor* InAIActor);

	/**
	 * spawn ai at specified point.
	 * @param WorldContextObject  Object that we can obtain a world context from
	 * @param AIAssetTag		  AI unique type identification
	 * @param Transform		      World Transform to spawn on
	 * @param AISpawnType		  AI spawn type
	 * @param FindNavPoint	      Whether to find navigation points near the given point
	 * @param NavExtent		      The search range to use when finding navigation points
	 * @return					  ANeonAICharacter that just spawned
	 */
	UFUNCTION(BlueprintCallable, Category = "AISpawning", DisplayName = "SpawnAIAtLocation", meta = (WorldContext = "WorldContextObject"))
	static ANeonAICharacter* SpawnAIAtLocation(const UObject* WorldContextObject, TSubclassOf<AAIController> AIController, TSubclassOf<APawn> Pawn, const FTransform& Transform, UBehaviorTree* BehaviorTree = nullptr,  ENeonAISpawnType AISpawnType = ENeonAISpawnType::POI, bool FindNavPoint = false, const FVector& NavExtent = FVector(100.f, 100.f, 200.f));

	
	/**
	 * 以开发模式在指定位置生成 AI 角色。
	 * 此函数主要用于开发阶段，方便快速生成带有特定属性的 AI 角色。
	 * 开发者可以通过传入不同的游戏标签和主要数据资产来定制生成的 AI 角色。
	 * 
	 * @param WorldContextObject 用于获取世界上下文的对象。通过该对象可以获取游戏世界的相关信息，如地图、实体等。
	 * @param AITag AI 的唯一类型标识标签，用于区分不同类型的 AI。不同的标签对应不同属性和行为的 AI 角色。
	 * @param Transform AI 角色生成时的世界变换信息，包括位置、旋转和缩放。决定了 AI 角色在游戏世界中的初始状态。
	 * @param OverrideBehavior 覆盖行为标签，用于指定 AI 角色的行为。
	 * @param OverridePrimaryDataAssets 包含 AI 角色主要属性数据的资产数组，用于配置 AI 的行为、外观等属性。
	 * @return 新生成的 ANeonAICharacter 指针，如果生成失败则返回 nullptr。
	 */
	UFUNCTION(BlueprintCallable, Category = "AISpawning", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "OverrideBehavior, OverridePrimaryDataAssets"))
	static ANeonAICharacter* NeonCreateAICharacterDev(const UObject* WorldContextObject, const FGameplayTag& AITag, const FTransform& Transform, const FGameplayTag& OverrideBehavior, TArray<UNeonAIPrimaryDataAsset*> OverridePrimaryDataAssets);

#pragma region [Utility]
	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static FNeonAIHandle GetInvalidAIHandle();

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static bool IsAIHandleValid(const FNeonAIHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static FNeonAIHandle GetAIHandleFromActor(const AActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static int32 GetAIHandleIndex(const FNeonAIHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static int32 GetAIHandleSerialNumber(const FNeonAIHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static FNeonAIHandle MakeAIHandle(int32 Index, int32 SerialNumber);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Handle")
	static FString GetAIHandleDescription(const FNeonAIHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Pointer")
	static bool IsNeonAICharacterPtrValid(const FNeonAICharacterPtr& Ptr);

	UFUNCTION(BlueprintPure, Category = "Neon|AI|Pointer")
	static ANeonAICharacter* ResolveNeonAICharacterPtr(const FNeonAICharacterPtr& Ptr);
	
	/** Tries to find an ability system component on the actor and cast to UGSCAbilitySystemComponent, will use AbilitySystemInterface or fall back to a component search */
	UFUNCTION(BlueprintPure, Category = "GAS|Components")
	static ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent(const AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static FVector TryGetTargetControllerDirection(AActor* Actor, bool bOnlyYaw = true);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static float GetAngleDifferenceBetweenTwoVector(FVector A, FVector B, bool bProjectToXY = true);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static FVector ClampDirection(FVector Direction, FVector ForwardDir, FProjectileAimClampParams Params);


	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static void CalculateAimingDirection(UPARAM(ref) FVector& CurrentAimingDirection, FVector StartLocation, FVector TargetLocation, FVector ForwardDirection,
	                                     float DeltaTime, FProjectileAimClampParams Params);

	UFUNCTION(BlueprintPure, Category="Neon|AI|Utility")
	static AActor* GetTargetActor(AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static FVector GetInvalidLocation() { return FAISystem::InvalidLocation; }

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Utility")
	static bool IsValidLocation(FVector Location) { return FAISystem::IsValidLocation(Location); }

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	static UObject* GetDuplicatedObject(UObject* Source, UObject* Outer = nullptr, const FName& Name = NAME_None);
	
	UFUNCTION(BlueprintCallable, Category = "Utility")
	static float CalculateDistanceToAICharacter(const ANeonAICharacter* AICharacter, const AActor* TargetActor, ENeonAIDistanceCalculateMethod CalculateMethod, bool bIgnoreZ = false);

	/**
	 * Check if target actor is hostile to origin actor (uses Lyra team system).
	 *
	 * @param Origin Source actor checking hostility
	 * @param Target Target actor to check hostility against
	 * @return true if actors are hostile to each other
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static bool IsHostile(AActor* Origin,AActor* Target);

	static EAngleDirection GetAIDesiredInputDirection(const class UNeonAIAbilityBase* AIAbility, FRotator* OutRotation = nullptr);

	
#pragma endregion 

#pragma region [Focus]
	/**
	 * Set AI Controller's focus to a specific actor.
	 *
	 * @param AIController The AI controller to set focus for
	 * @param Actor The actor to focus on
	 * @param InPriority Priority level for this focus (default is Gameplay)
	 * @param bUpdateControllerLocationImmediately
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static void NeonSetFocus(AAIController* AIController, AActor* Actor, ENeonAIFocusPriority InPriority = ENeonAIFocusPriority::Gameplay, bool
	                         bUpdateControllerLocationImmediately = true);

	/**
	 * Set AI Controller's focus to a specific world location.
	 *
	 * @param AIController The AI controller to set focus for
	 * @param FocalPoint World location to focus on
	 * @param InPriority Priority level for this focus (default is Gameplay)
	 * @param bUpdateControllerLocationImmediately
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static void NeonSetFocalPoint(AAIController* AIController, FVector FocalPoint, ENeonAIFocusPriority InPriority = ENeonAIFocusPriority::Gameplay, bool
	                              bUpdateControllerLocationImmediately = true);

	/**
	 * Clear AI Controller's focus at the specified priority level.
	 *
	 * @param AIController The AI controller to clear focus for
	 * @param InPriority Priority level of focus to clear (default is Gameplay)
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static void NeonClearFocus(AAIController* AIController, ENeonAIFocusPriority InPriority = ENeonAIFocusPriority::Gameplay);
#pragma endregion
	
#pragma region [Frustum]

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Frustum")
	static bool ConeCheck(FVector Origin, FVector Direction, FVector Target, const float ConeHalfAngle, const float Range = -1.f);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Frustum")
	static void DrawDebugCone(UWorld* World, FVector Origin, FVector Direction, FVector Target, const float ConeHalfAngle, const float Range, const FColor Color, float Duration = 1.f, float Thickness = 1.f);

	// 判断点在3D空间中相对于一条线的位置
	// Direction: 用于确定"左右"的参考方向（通常是上向量）
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Frustum")
	static float IsPointOnLeftSide3D(const FVector& LineStart, 
							 const FVector& LineEnd, 
							 const FVector& Point,
							 const FVector& Direction);

	/**
	 * Creates a view frustum volume from the given parameters.
	 *
	 * @param ViewerLocation Origin point of the frustum
	 * @param ViewerRotation Rotation of the frustum
	 * @param FOV Field of view angle in degrees
	 * @param AspectRatio Width/Height ratio of the frustum (default is 16:9)
	 * @return FConvexVolume representing the view frustum
	 */
	static FConvexVolume CreateFrustumVolume(FVector ViewerLocation, const FRotator& ViewerRotation, float FOV, float AspectRatio = 1.778f);

	/**
	 * Creates a view frustum volume for the given actor.
	 *
	 * @param Actor Actor to create frustum for (uses actor's location and rotation)
	 * @param OverrideFOV Optional FOV override value (-1 to use actor's camera FOV)
	 * @return FConvexVolume representing the view frustum
	 */
	static FConvexVolume CreateFrustumVolumeForActor(class AActor* Actor, float OverrideFOV = -1.f);

	/**
	 * Finds direction to escape from a frustum.
	 *
	 * @param Frustum The frustum volume to escape from
	 * @param Location Current location to calculate escape from
	 * @param bRandomChoose If true, randomly chooses escape direction, otherwise uses closest plane
	 * @return Direction vector to escape the frustum
	 */
	static FVector FindEscapeDirectionInFrustum(const FConvexVolume& Frustum, const FVector& Location, bool bRandomChoose = false);

	/**
	 * Draw debug visualization of a frustum volume.
	 *
	 * @param World World context object
	 * @param Frustum Frustum volume to visualize
	 * @param Color Color to draw the frustum
	 * @param Duration How long to display the debug lines (0 = single frame)
	 * @param Thickness Thickness of debug lines
	 */
	static void DrawDebugFrustum(class UWorld* World, const FConvexVolume& Frustum, const FVector Origin, const float Range, const FColor Color = FColor::Orange, float Duration = 0.f, float Thickness = 0.f);

	/**
	 * 近似计算目标Actor在指定观察者视野中所占的面积比例。
	 * 这个比例表示 Actor 的近似球体投影面积相对于观察者总视野面积的比例。
	 * 例如，返回值为 0.1 表示目标 Actor 的投影约占屏幕总可视面积的 10%。
	 * 如果目标完全填充视野（例如摄像机在其内部），则返回 1.0。
	 *
	 * @param WorldContextObject 用于获取游戏世界上下文的对象。
	 * @param ObserverActor 作为观察基准的Actor（通常是玩家角色或拥有激活摄像机的Actor）。
	 * @param TargetActor 要计算大小的目标Actor。
	 * @param TargetRadius 近似代表目标Actor的球体的半径（单位：UU）。
	 * @return 返回一个浮点数，表示目标Actor的近似视觉面积比例。如果无法计算，则返回0.0。
	 */
	UFUNCTION(BlueprintCallable, Category = "Vision Utilities", meta = (WorldContext = "WorldContextObject"))
	static float CalculateApproximateVisualAreaRatio( // Renamed
		const UObject* WorldContextObject,
		const AActor* ObserverActor,
		const AActor* TargetActor,
		float TargetRadius
	);

	/**
	 * 根据给定的摄像机、距离和物体半径，近似计算物体在视野中所占的面积比例。
	 * 这个比例表示物体的近似球体投影面积相对于摄像机总视野面积的比例。
	 *
	 * @param PlayerCameraManager 玩家的摄像机管理器。
	 * @param DistanceToTarget 物体与摄像机之间的3D直线距离（单位：UU）。
	 * @param TargetObjectRadius 物体的半径（单位：UU）。
	 * @return 返回一个浮点数，表示物体的近似视觉面积比例。如果无法计算，则返回0.0。
	 */
	UFUNCTION(BlueprintPure, Category = "Vision Utilities") // Renamed
	static float CalculateApproximateVisualAreaRatioFromDistance( // Renamed
		const APlayerCameraManager* PlayerCameraManager,
		float DistanceToTarget,
		float TargetObjectRadius
	);

	static APlayerCameraManager* GetPlayerCameraManagerFromObserver(const UObject* WorldContextObject, const AActor* ObserverActor);
#pragma endregion
	
#pragma region [Condition]
	// TODO: 添加接口，直接检查一组Condition，直接返回最先为True的下标，复用QueryContext，提高效率
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static bool CheckNeonAICondition(ANeonAICharacter* NeonAI, const AActor* TargetActor, const FNeonAIConditionQueryDefinition& ConditionQuery, bool
	                                 bPassTargetCheck = false);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static bool CheckNeonAIInjuredCondition(ANeonAICharacter* NeonAI, const FNeonAIInjuredConditionQueryDefinition& ConditionQuery);

	// 检测一组ConditionMontage，返回第一个为True的Montage
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static UAnimMontage* CheckNeonAIConditionMontages(ANeonAICharacter* NeonAI, const TArray<FNeonAIConditionMontageConfig>& ConditionMontageConfigs, int32 StartCheckIndex = 0);
	
#pragma endregion
	
#pragma region [Injured]
	
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static bool IsNeonAIInjured(ANeonAICharacter* Character, const FNeonAILimbInjuredCheckData& InjuredCheckData);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static bool IsInjured(const ENeonAILimbInjuredFlags InjuredFlags, const FNeonAILimbInjuredCheckData& CheckData);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|AI")
	static int GetLimbInjuredFlagCount(const ENeonAILimbInjuredFlags InFlags);
#pragma endregion 

#pragma region [Predict]
	/**
	 * Predict future location of an actor based on current velocity.
	 *
	 * @param Actor Actor to predict location for
	 * @param PredictTime Time in seconds to predict ahead
	 * @param bPredictZ Whether to include Z axis in prediction
	 * @param bUseAcceleration Whether to account for acceleration in prediction
	 * @return Predicted world location
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Predict")
	static FVector PredictActorLocation(const AActor* Actor, float PredictTime, bool bPredictZ = false, bool bUseAcceleration = false);

	/**
	 * Predict future location of a target actor relative to an origin actor.
	 *
	 * @param Origin Source actor (typically AI or projectile source)
	 * @param Target Target actor to predict location for
	 * @param MaxPredictTime Maximum time in seconds to predict ahead
	 * @param bPredictTargetZ Whether to include Z axis in target prediction
	 * @param bPredictTargetAcc Whether to account for target's acceleration
	 * @return Predicted world location of target
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Predict")
	static FVector PredictTargetActorLocation(const AActor* Origin, const AActor* Target, float MaxPredictTime, bool bPredictTargetZ = false, bool bPredictTargetAcc = false, bool bEnableBackwardPredictLocation = false);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Predict")
	static float CalcVelocityDirectionToTargetPredictLocation(ACharacter* SelfCharacter, ACharacter* TargetCharacter, bool bPredictTargetZ, FVector& OutMoveDir, FVector& OutInterceptPoint);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Predict")
	static float CalcLaunchVelocity(ACharacter* Character, FVector EndLocation, FVector& OutLaunchVelocity,
	                                float ExpectJumpHorizontalSpeed = 1000.f, float HeightThreshold = 100.f, float MaxJumpHeight = 1000.f, bool
	                                bCanModifyHorizontalSpeed = true, float MinModifyRatio = 0.5, float MaxModifyRatio = 1.5,
									bool bEnablePathCheck = false, TEnumAsByte<ECollisionChannel> PathCheckChannel = ECC_WorldStatic, 
									bool bCheckSecondHalfPath = true, bool bDebug = false);
#pragma endregion

#pragma region [Behavior State]
	
	UFUNCTION(BlueprintCallable)
	static ACharacter* GetClosestPlayerCharacterInRange(
		const UObject* WorldContextObject,
		const FVector& MyLocation,
		float Range,
		bool bIgnoreDead = true,
		bool bIgnoreAI = true
	);
#pragma endregion

#pragma region [Navigation]

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Navigation")
	static UNavigationSystemV1* GetCurrentNavigationSystem(UWorld* LocalWorld);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Navigation")
	static ANavigationData* GetNavDataForProps(UNavigationSystemV1* NavigationSystem, const FNavAgentProperties& NavAgentProperties);

	/** 同步查询导航路径，并根据请求缓存结果 */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Navigation")
	static bool QueryNavPathSync(AActor* PathOwner, const FVector& StartLocation, const FVector& EndLocation, UNavigationPath*& OutPath);

	/** 使用默认导航数据同步查询路径（无特定控制器/Owner） */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Navigation", meta = (WorldContext = "WorldContextObject"))
	static bool QueryNavPathSyncWithDefaultNavData(const UObject* WorldContextObject, const FVector& StartLocation, const FVector& EndLocation, UNavigationPath*& OutPath);

	/** 获取指定Actor对应的导航数据（基于WorldContext解析NavSys与AgentProps） */
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Navigation", meta = (WorldContext = "WorldContextObject"))
	static ANavigationData* GetNavDataForActor(const UObject* WorldContextObject, const AActor* Actor);


#pragma endregion

#pragma region [Perception]
	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Percption")
	static bool IsTargetInAISightSense(AAIController* AIController, AActor* TargetActor);

	UFUNCTION(BlueprintCallable, Category = "Neon|AI|Percption")
	static bool WasTargetInAISightSense(AAIController* AIController, AActor* TargetActor, float TimeWindow, bool bUseStimulusTime);

	
#pragma endregion

#pragma region [Anim]

	// 评估动画蒙太奇选择表，获取相应的蒙太奇对象
	UFUNCTION(BlueprintCallable, Category = "Neon AI Pawn Data")
	static UAnimMontage* EvaluateAnimMontageChooser(const UChooserTable* AnimChooserTable, FNeonAIAnimMontageChooserFilterParams& FilterParams, FNeonAIAnimMontagePlaybackParams& OutPlaybackParams);

#pragma endregion 
};
