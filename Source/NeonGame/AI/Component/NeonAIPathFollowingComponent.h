#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAICommon.h"
#include "AI/Character/NeonAICharacter.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystemTypes.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "RootMotion/VMM_Types.h"
#include <Curves/Spline.h>
#include "Components/SplineComponent.h"
#include "NeonAIPathFollowingComponent.generated.h"

struct FNeonPathCacheEntry
{
	FVector StartLocation = FAISystem::InvalidLocation;
	FVector EndLocation = FAISystem::InvalidLocation;
	TWeakObjectPtr<const ANavigationData> NavigationData = nullptr;
	TSubclassOf<UNavigationQueryFilter> FilterClass = nullptr;
	FPathFindingResult PathResult;
	double ExpireTime = 0.0;
	uint8 FailureCount = 0;

	bool IsExpired(const double CurrentTime) const
	{
		return ExpireTime > 0.0 && CurrentTime > ExpireTime;
	}
};

UCLASS(ClassGroup=AI, meta = (BlueprintSpawnableComponent), hidecategories = (Sockets, Collision, Activation), Config=NeonAI)
class UNeonAIPathFollowingComponent : public UPathFollowingComponent
{
	GENERATED_BODY()
	
public:
	UNeonAIPathFollowingComponent();

	virtual void RegisterComponentTickFunctions(bool bRegister) override;

	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void UpdatePathSegment() override;

	virtual void FollowPathSegment(float DeltaTime) override;

	virtual void OnPathFinished(const FPathFollowingResult& Result) override;

	virtual bool HasReachedCurrentTarget(const FVector& CurrentLocation) const override;

	virtual bool HasReachedDestination(const FVector& CurrentLocation) const override;

	virtual void UpdateDecelerationData() override;

	virtual bool ShouldStopMovementOnPathFinished() const override;

	virtual void Reset() override;

	virtual void FollowPathSegment_VMM(float DeltaTime);

	virtual FVector GetMoveFocus(bool bAllowStrafe) const override;
public:
	UPROPERTY(BlueprintReadOnly,EditDefaultsOnly,Category = "MoveTo")
	float	OverrideAcceptCurrentTargetRadius = -1.f;


	UFUNCTION(BlueprintCallable, Category = "VMM")
	bool IsUsingVMMMovement() const;

	UFUNCTION(BlueprintCallable, Category = "VMM")
	UNeonCharacterMovementComponentBase* GetVMMMovementComponent() const;

	UFUNCTION(BlueprintCallable, Category = "VMM")
	class ANeonCharacterBase* GetVMMCharacter() const;

	FVector GetVMMMoveFocus(bool bAllowStrafe) const;

	UFUNCTION(BlueprintCallable)
	void K2_SetStopMovementOnFinish(bool bStop);

	UFUNCTION(BlueprintCallable)
	bool K2_IsStopMovementOnFinish() const;

	// 清除请求停步标志
	UFUNCTION(BlueprintCallable)
	void ClearRequestStopMovement();

	// 设置请求停步延迟帧数
	UFUNCTION(BlueprintCallable)
	void SetRequestStopMovementDelayFrame(int32 DelayFrame);

	// 请求停步
	UFUNCTION(BlueprintCallable)
	void RequestStopMovement(int32 DelayFrame = -1);

	UFUNCTION(BlueprintPure,Category = "Neon Path")
	FVector GetLastPathDestination() const;

	bool ArePointsConnected(const FVector& StartLocation, const FVector& EndLocation) const;

	UFUNCTION(BlueprintPure, Category = "Neon Path")
	float GetCachedBrakingDistance() const { return CachedBrakingDistance;}

	void StoreCachedPathResult(const FVector& StartLocation, const FVector& EndLocation, const ANavigationData* NavData, const TSubclassOf<UNavigationQueryFilter>& FilterClass, const FPathFindingResult& Result);

	bool TryGetCachedPathResult(const FVector& StartLocation, const FVector& EndLocation, const ANavigationData* NavData, const TSubclassOf<UNavigationQueryFilter>& FilterClass, FPathFindingResult& OutResult) const;

	static float GetCachedPathLifetimeSeconds();
	static float GetCachedPathLocationTolerance();
	static int32 GetCachedPathMaxEntries();
	static int32 GetCachedPathMaxFailureRetry();
	static bool IsPathCacheEnabled();

#pragma region SplineMoveTo
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo")
	bool	bEnableSplineMoveTo;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo|Debug")
	bool	bDebugSplineMoveTo;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo|Debug")
	bool	bDebugAppliedForces;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo|Debug")
	bool	bDebugDesiredRotation;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo|Debug")
	bool	bDebugPredictedTrajectory;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "SplineMoveTo|Debug")
	float   DebugScale = 1.f;



	//弧线的曲率，越大越弯
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo", meta = (UIMin = "0", UIMax = "5", ClampMin = "0"))
	float	TrajectoryCurvature = 1.0f;

	/**
	* 生成弧线的最小距离，如果小于这个距离就就走直线
	*/
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo", meta = (UIMin = "0"))
	float MinSegmentLengthCurvature = 100.0f;

	UPROPERTY(EditAnywhere, Category = "SplineMoveTo", meta = (UIMin = "0"))
	float ReachRadiusOnSpline = 60.0f;

	/**
	 * Distance increment on the spline each time we reach the current distance target on spline.
	 */


	//一旦速率倍率小于等于这个阈值，就会执行原地转向,否则弧形移动都不会使用
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters")
	float MinCanTurnInPlaceSpeedRate = 0.1f;
	/**
	真实的最大速度，通过这个速度和下面的曲线算出的平均速度，有一个缩放倍率，角度越大，速度越慢，低到一定的阈值就直接原地转身。
	*/
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters")
	float RealMaxSpeed = 600.0f;

	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters")
	float CheckSplineValidDistance = 200.f;
	/**
		根据AI与目标方向角度绝对值大小，算出速度倍率，低于一定的阈值就不执行spline move to，而是原地转身
	*/
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters|Curves")
	FRuntimeFloatCurve RotationRateToSpeedRatio;

	//AI旋转速度，横轴是距离终点的距离，纵轴是输出的速度，这个是初始rate，会随着距离终点越来越近，速度越来越快， 保证不会超出终点，根据这个速度和移动速度，进行CMC模拟移动，输出一个弧形轨迹
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters|Curves")
	FRuntimeFloatCurve RotationRateCurve;

	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Essentials Parameters|Curves")
	FRuntimeFloatCurve RotationRateMulitiplyCurve;


	//AI旋转时间，横轴是距离终点的距离，纵轴是输出的时间
	//UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Curves")
	//FRuntimeFloatCurve RotationTimeCurve;

	//默认最小的预测spline的下一个位置，防止不动
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following")
	float MinDistanceIncrementAlongSpline = 50.0f;


	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	float SimulateDeltaTime = 0.1f;

	//生成弧线的时候，当方向旋转到小于多少角度，将不再旋转，直接连到终点，降低无用的消耗。
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	float BreakSplineGenerateMinAngle = 2.5f;


	/**
	 * Added the DistanceIncrementSpline when the player velocity increase.
	 * Without that when we speed up time, the PathFollowing can break. The value is an additional distance in centimeter.
	 * This value is the maximum distance added when the AI reach full velocity.
	 */
	//UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	//float VelocityBoostDistanceIncrementSpline = 900.0f;


	/**
 * If the normalized velocity decrease under that value the current target on spline is skipped.
 * Range (0-1). Useful to avoid getting stuck.
 */
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following")
	float MinVelocitySizeSkipSplinePoint = 20.f;

	/**
* Max distance the target on spline can go when the AI is blocked.
*/
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	float MaxDistanceProgressOnSplineWhenBlocked = 300.0f;


	/**
* If the closest point distance on spline is greater than that number this point become the new target.
*/
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	float MinDistanceSkip = 50.0f;


	/**
 * Allows the AI to follow moving target without regenerating the spline everytime.
 * If increased, the AI will regenerate the spline less often and if decrease it will regenerate more often.
 * We regenerate spline only if Distance (NewPoint, LastValidPoint) >  RadiusEndPointRegenerateSpline.
 */
	UPROPERTY(EditAnywhere, Category = "SplineMoveTo|Path Following|Advanced")
	float RadiusEndPointRegenerateSpline = 600.0f;


	UFUNCTION(BlueprintPure,Category = "SplineMove")
	bool	IsAIUseSplineMoveTo() const;

	//判断当前的角度能不能使用spline move to，否则使用原地转身
	UFUNCTION(BlueprintPure, Category = "SplineMove")
	bool	IsCurrentAngleCanUseSplineMoveTo() const;

	FVector GetCurrentDistSplineTangent() const;


protected:

	float FindAICharacterDeltaAngleForDesiredDirection(const FVector DesiredDirection) const;

	
	virtual void SetMoveSegment(int32 SegmentStartIndex) override;
	
	void GeneratePathForCurrentSegmentAutomaticMethod(int32 SegmentStartIndex,
		float TangentScaleMultiplier);

	bool IsSplinePathValid(/*const USplineComponent* SplineComponent,*/
		float DistanceIncrement) const;

	/**
 * Get point on spline, (Projected on navmesh)
 * @param Distance Distance on spline.
 * @param SplineComponent The current spline component.
 * @param OverrideZ Override the Z component of the result. Used the put it at Player bottom capsule position. (-1 = Don't override)
 * for the projection on navmesh (closer to navmesh).
 * @param NormalizedVelocity Normalized velocity (Real Speed)
 * @param Debug
 * @return The point on spline.
 */
	FVector GetPointOnSpline(float Distance,  float OverrideZ) const;

	void ResetFocusPoint(const FVector CurrentLocation);


	// Update the focus point (where the AI look at) when following segment. 
	void UpdateFocusPoint(float DeltaTime, FVector CurrentLocation);

	float GetVMMAIFocusDistance() const;

	FVector InterpVectorByRotation(const FVector& Current, const FVector& Target, float InterpSpeed,
		float DeltaTime);

	// Regroup all follow segment debugs.
	void DebugFollowSegment(FVector CurrentLocation) const;

	void DrawDebugPredictedTrajectory() const;


#pragma region SplineTool



	void AddPointToNavMeshPathSpline(const FVector& Position);

	FVector GetTangentAtSplinePoint(int32 PointIndex) const;

	void SetTangentAtSplinePoint(int32 PointIndex, const FVector& InTangent);

	void SetLocationAtSplinePoint(int32 PointIndex, const FVector& InLocation, bool bUpdateSpline);

	float GetDistanceAlongSplineAtLocation(const FVector& InLocation) const;

	//获得当前最安全的位置的距离，也就是提前预测的point点的位置
	float GetSafeDistanceAlongSplineAtLocation(const FVector& InLocation) const;

	float GetTimeAtDistanceAlongSpline(float Distance) const;

	FVector GetLocationAtDistanceAlongSpline(float Distance) const;

	void UpdateSpineControllerTarget(const float DeltaTime);
#pragma endregion

private:
	// Temp value to know if the segment is long enough or not.
	bool IsSegmentLongEnoughForCurvature = false;
	
	// Cache the spline position at distance ProgressDistanceOnSpline.
	FVector SplineTargetPosition = FVector::ZeroVector;

	FSpline NavMeshPathSpline = FSpline(2);

	//FSplineCurves NavMeshPathSpline2;


	// Last valid end of segment target.
	FVector LastValidEndPointSpline;

	// Cache old segment direction.
	FVector OldDirection = FVector::ZeroVector;

	// The next point on spline (Distance on spline) that the AI should reach.
	float ProgressDistanceOnSpline = 0.0f;

	// Cache the current SplineLength.
	float CurrentSplineLength = 0.0f;

	bool ForceRegenerateSplineRepath = false;

	// Cache of how much the curvature of the spline has been reduced for the current spline.
	float CurrentTrajectoryCurvatureReduction = 0.0f;

	// The targeted focus point (FocusPoint try to reach that value).
	FVector TargetFocusPoint = FVector::ZeroVector;

	// The FocusPoint (used if UseControllerDesiredRotation is checked on the character).
	FVector FocusPoint = FVector::ZeroVector;
	// Tries to reach TargetMoveVector.
	FVector CurrentMoveVector = FVector::ZeroVector;

#pragma endregion 

protected:
	void TickRequestStopMovement(float DeltaTime);

	virtual void UpdateMoveFocus() override;

	UPROPERTY(Transient)
	float DecelerationStopTime = 0.f;

	// 请求停步标志保持帧数
	int32 RequestStopMovementStayFrame = 0;

	uint8 bRequestStopMovement : 1 = false;

private:
	// 请求停步延迟帧数
	int32 RequestStopMovementDelayFrame = -1;

	uint32 LastCachedBrakingDistanceTime = 0;

	mutable TArray<FNeonPathCacheEntry> PathCacheEntries;
	//记录一下最后一次寻路的终点，方便之后停步warping使用
	FVector LastPathDestination;

protected:
#pragma region PathOptimization
	// 在边缘处的路径偏移值
	UPROPERTY(EditAnywhere, Category = Pathfinding)
	float OffsetFromCornersDistance = 0.0f;

	// 寻路之后做一次路径修正
	virtual void OnPathUpdated() override;
#pragma endregion
};
