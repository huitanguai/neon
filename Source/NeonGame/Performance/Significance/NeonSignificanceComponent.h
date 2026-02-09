#pragma once
#include "CoreMinimal.h"
#include "NeonSignificanceTypes.h"
#include "SignificanceManager.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "Components/ActorComponent.h"
#include "HAL/IConsoleManager.h"
#include "NeonSignificanceComponent.generated.h"

class UNeonAIBehaviorStateComponent;
class UNeonAIHatredComponent;
class UBrainComponent;
class UNeonSignificanceProfileGroup;
class UNiagaraComponent;
class UCharacterMovementComponent;
class UAkComponent;
DECLARE_LOG_CATEGORY_EXTERN(LogNeonSignificance, Log, All);

DECLARE_STATS_GROUP(TEXT("NeonSignificanceSystem"), STATGROUP_NeonSignificanceSystem, STATCAT_NeonSignificance);

DECLARE_CYCLE_STAT_EXTERN(TEXT("Calculate Significance"), STAT_CalcuSiginificace, STATGROUP_NeonSignificanceSystem,);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
struct FNeonSignificanceCVars
{
	static TAutoConsoleVariable<int32> CVarNeonSignificanceDebug;
	static TAutoConsoleVariable<int32> CVarNeonSignificanceAnim;
	static TAutoConsoleVariable<int32> CVarNeonSignificanceTick;
	static TAutoConsoleVariable<float> CVarNeonSignificanceSetValue;
	//static TAutoConsoleVariable<float> CVarNeonSignificanceClientGreaterThanServer;
};
#endif

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSignificanceChanged, ENeonSignificanceLevel, SignificanceLevel, float, SignificanceValue);

UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UNeonSignificanceComponent : public UActorComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:
	UNeonSignificanceComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// INeonObjectPoolInterface
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType) override;

protected:
	/** Choose whether or not significance optimization should be enabled */
	UPROPERTY(EditDefaultsOnly, Category = Significance, ReplicatedUsing = OnRep_ActivateSignificance)
	bool bActivateSignificance = true;

	/** Whether components can stop ticking when tick interval exceeds the threshold */
	UPROPERTY(EditDefaultsOnly, Category = Significance, ReplicatedUsing = OnRep_AllowStopTickOnHighInterval)
	bool bAllowStopTickOnHighInterval = true;

	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (ClampMin = 1, ClampMax = 5, UIMin = 1, UIMax = 5))
	float PauseTickThreshold = 1.f; // 当Tick间隔大于等于阈值时，允许停止Tick

	/*fuzzy ranged significance */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	bool bFuzzyRangeSignificance = true;

	/** Choose Post Significance Type: None - The object has no post work to be done, Concurrent - The object's post work can be done safely in parallel, Sequential - The object's post work must be done sequentially */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonPostSignificanceType PostSignificanceType = ENeonPostSignificanceType::Sequential;

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float TimeToForgetRenderedActor = 0.1f;

	/** Parameter used for the calculations of the Actor significance level when significance decision mode is set to Render */
	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance, meta = (EditCondition = "SignificanceDecisionMode == ENeonSignificanceDecisionMode::Render"))
	FNeonSignificanceRenderDMPs RenderModeParameters = FNeonSignificanceRenderDMPs(ENeonSignificanceLevel::Highest, ENeonSignificanceLevel::Lowest);

	/** Array grouping parameters used for the calculations of the Actor significance level when significance decision mode is set to Distance */
	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (EditCondition = "SignificanceDecisionMode == ENeonSignificanceDecisionMode::Distance"))
	TArray<FNeonSignificanceDistanceDMPs> DistanceModeParameters = {
		{FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel::Highest, 1000.0f)},
		{FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel::High, 1500.0f)},
		{FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel::Medium, 3000.0f)},
		{FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel::Low, 6000.0f)},
		{FNeonSignificanceDistanceDMPs(ENeonSignificanceLevel::Lowest, 6000.0f)}
	};


	/** Array grouping parameters used for the calculations of the Actor significance level when significance decision mode is set to DistanceAndRender */
	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (EditCondition = "SignificanceDecisionMode == ENeonSignificanceDecisionMode::DistanceAndRender"))
	TArray<FNeonWeightedSignificanceDistanceAndRenderDMPs> DistanceAndRenderModeParameters = {
		{FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel::Highest, ENeonSignificanceLevel::High, 1000.0f, 1.0f)},
		{FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel::Highest, ENeonSignificanceLevel::Medium, 4000.0f, 1.0f)},
		{FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel::High, ENeonSignificanceLevel::Low, 6000.0f, 1.0f)},
		{FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel::Medium, ENeonSignificanceLevel::Lowest, 8000.0f, 0.5f)},
		{FNeonWeightedSignificanceDistanceAndRenderDMPs(ENeonSignificanceLevel::Lowest, ENeonSignificanceLevel::Lowest, 8000.0f, 0.5f)}
	};

	UPROPERTY(EditDefaultsOnly, Category = Significance, meta = (EditCondition = "SignificanceDecisionMode == ENeonSignificanceDecisionMode::DistanceAndRender"))
	TArray<FNeonSignificanceScreenSizeDMPs> ScreenSizeModeParameters = {
		{FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel::Highest, 0.5f)},
		{FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel::High, 0.3f)},
		{FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel::Medium, 0.2f)},
		{FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel::Low, 0.1f)},
		{FNeonSignificanceScreenSizeDMPs(ENeonSignificanceLevel::Lowest, 0.1f)}
	};

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> OptimizedMovementParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.0f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 0.1f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 0.5f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.0f)}
	};

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> OptimizedSkeletalMeshParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.0f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 0.1f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 0.5f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.0f)}
	};

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceLevelOptimizedParameters> OptimizedAkOcclusionIntervals = {
		{FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel::Highest, {0.2f, 0.f})},
		{FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel::High, {0.f, 1.f})},
		{FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel::Medium, {0.f, 1.f})},
		{FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel::Low, {0.f, 30.1f})},
		{FNeonSignificanceLevelOptimizedParameters(ENeonSignificanceLevel::Lowest, {0.f, 100.1f})}
	};

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> CommonOptimizedTickParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.0f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 0.1f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 0.2f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.0f)}
	};


	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> StrongOptimizedTickParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 1.f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 1.f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 1.f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.f)}
	};

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	bool bEnableSkeletalMeshURO = false;

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<int32> UROFrameSkipTable = {
		0, 0, 1, 2
	};

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FColor> SignificanceLevelDebugColors = {
		FColor::Red,
		FColor::Green,
		FColor::Blue,
		FColor::Yellow,
		FColor::White,
	};

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	TSet<TSubclassOf<UActorComponent>> ExcludedCommonSignificanceComponentClasses;
	
private:
	bool InitializeParameters();
	bool InitializeRenderParameters();
	bool InitializeDistanceParameters();
	bool InitializeDistanceAndRenderParameters();

	UPROPERTY()
	TArray<float> SignificanceEnumToFloats = {1.0f, 0.75f, 0.5f, 0.25f, 0.0f};

	UPROPERTY()
	bool bWasDistanceParameterArrayInitialized{false};

	UPROPERTY()
	bool bWasAngleParameterArrayInitialized{false};

	UPROPERTY()
	bool bWasDistanceAndRenderParameterArrayInitialized{false};

	UPROPERTY()
	bool bWasDistanceAndAngleParameterArrayInitialized{false};

	UPROPERTY()
	bool bWasWeightedDistanceAndRenderParameterArrayInitialized{false};

	UPROPERTY()
	bool bWasWeightedDistanceAndAngleParameterArrayInitialized{false};

public:
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceType SignificanceType;

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceDecisionMode SignificanceDecisionMode = ENeonSignificanceDecisionMode::DistanceAndRender;

	UFUNCTION(BlueprintCallable, Category = Significance)
	static ENeonSignificanceLevel GetActorSignificanceLevel(AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = Significance)
	float GetSignificance() const;

	UFUNCTION(BlueprintCallable, Category = Significance)
	ENeonSignificanceLevel GetComponentOwnerSignificanceLevel() const;

	UFUNCTION(BlueprintCallable, Category = Significance)
	void ActivateSignificance();

	UFUNCTION(BlueprintCallable, Category = Significance)
	void DeactivateSignificance();

	UFUNCTION(BlueprintCallable, Category = Significance)
	bool IsSignificanceActive() const;

	UFUNCTION(BlueprintCallable, Category = Significance)
	void SetSignificanceActive(bool bInActivate);

	UFUNCTION(BlueprintCallable, Category = Significance)
	bool IsStopTickOnHighIntervalEnabled() const;

	UFUNCTION(BlueprintCallable, Category = Significance)
	void SetStopTickOnHighIntervalEnabled(bool bInEnable);

	UFUNCTION(BlueprintCallable, Category = Significance)
	float QuerySignificanceTickInterval();

	UFUNCTION()
	float ComputeBoundsScreenSize(float InDistToViewOrigin);
	
	bool WasOwnerActorRendered() const;

	UFUNCTION()
	virtual void OptimizeComponentTick(UActorComponent* InSceneComponent, float InTickInterval, bool bApplyImmediately = true) const;

	UFUNCTION()
	virtual void SetComponentTickIntervalAndApplyImmediately(UActorComponent* ActorComponent, float NewTickInterval) const;

	void OptimizeAkComponent(UAkComponent* AkComponent) const;

	virtual void OptimizeMovementComponent(ENeonSignificanceLevel SignificanceLevel) const;

	virtual void OptimizeSkeletalMeshComponent(ENeonSignificanceLevel SignificanceLevel) const;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> CharacterMovementComponent;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	FORCEINLINE ENeonSignificanceLevel GetSignificanceLevel() const { return CurrentSignificanceLevel; }
	
	FORCEINLINE ENeonGameplayLOD GetGameplayLODType() const
	{
		switch (CurrentSignificanceLevel) {
		case ENeonSignificanceLevel::Highest:
			return ENeonGameplayLOD::High;
			break;
		case ENeonSignificanceLevel::High:
			return ENeonGameplayLOD::High;
			break;
		case ENeonSignificanceLevel::Medium:
			return ENeonGameplayLOD::Medium;
			break;
		case ENeonSignificanceLevel::Low:
			return ENeonGameplayLOD::Low;
			break;
		case ENeonSignificanceLevel::Lowest:
			return ENeonGameplayLOD::Low;
			break;
		default:
			return ENeonGameplayLOD::Off;
		}
	}
	
private:
	void TryUnregisterComponentOwner(class USignificanceManager* InManager = nullptr);
	void UnregisterComponentOwner(UObject* InObject, class USignificanceManager* InManager = nullptr);

	UPROPERTY()
	TWeakObjectPtr<class AActor> Owner = nullptr;

	UPROPERTY()
	ENeonSignificanceLevel CurrentSignificanceLevel = ENeonSignificanceLevel::Highest;

	UPROPERTY()
	float CurrentSignificance = 0.f;

	UPROPERTY(Replicated)
	float ReplicatedSignificance = 0.f;

	double LastReplicatedSignificanceUpdateTimeStamp = -1.f;

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float SphereRadius = 150.f; //TODO vehicle、building...

	UPROPERTY()
	float DistToViewOrigin = 0.f;

	UPROPERTY()
	float ActorScreenSize = 0.f;

	static constexpr int ComputeBoundsScreenSizeMaxDist = 3000.f * 3000.f;

	float GetSignificanceLevelByRender(const bool bIsRendered);
	float GetSignificanceLevelByDistance(const float Distance);
	float GetSignificanceLevelByScreenSize(float ScreenSize);
	float GetSignificanceLevelByDistanceAndRender(const float Distance, const bool bIsRendered);
	float GetSignificanceLevelByDistanceAndRenderIgnoreScreenSize(const float Distance, const bool bIsRendered);

	FORCEINLINE static int GetIntIndexBasedOnSignificanceFloatValue(const float Significance) { return 4 - (4.0f * Significance); }
	FORCEINLINE float ConvertWeightBasedSignificanceFloatValueToRecognizableSignificanceFloatValue(const float Significance);

protected:
	virtual float SignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo, const FTransform& Viewpoint);
	virtual void PostSignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo, float OldSignificance, float Significance, bool bFinal);

	virtual bool IsOwnerStill() const;
public:
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FOnSignificanceChanged OnSignificanceChanged;
	
protected:
	virtual void OptimizeTickSignificance(float TickInterval, float StrongTickInterval);

private:
	void BroadcastNewSignificanceLevel(float Significance);
	void BroadcastNewSignificanceLevel(ENeonSignificanceLevel SignificanceLevel);
	void UpdateSkinnedComponentSignificance();
	void SetSkeletalMeshComponentUROParams(const TArray<int32>& FrameSkipTable) const;

	UPROPERTY()
	bool bRegisterObject = false;

	UFUNCTION()
	void OnRep_ActivateSignificance();

	UFUNCTION()
	void OnRep_AllowStopTickOnHighInterval();

protected:
	
	UPROPERTY(EditDefaultsOnly, Category=Profile)
	TObjectPtr<UNeonSignificanceProfileGroup> DefaultProfileGroup;

	UPROPERTY(Transient, VisibleAnywhere, Category=Profile)
	FNeonSignificanceRuntimeContext ProfileRuntimeContext;
};
