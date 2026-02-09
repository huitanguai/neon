// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonUltimateTrainMoveComponent.h"

#include "LyraLogChannels.h"
#include "NeonTrainCarriageBase.h"
#include "TimerManager.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"


// Sets default values for this component's properties
UNeonUltimateTrainMoveComponent::UNeonUltimateTrainMoveComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0333;
	SetIsReplicatedByDefault(true);
	bAutoActivate = true;
	//SetAsyncPhysicsTickEnabled(true);
	// ...
}


// Called when the game starts
void UNeonUltimateTrainMoveComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(ReplicatedDistanceTimerHandle,this,&UNeonUltimateTrainMoveComponent::UpdateReplicateCurrentMoveDistance,1.f,true);
	}
	MoveDirection = GetDirectionSign();

}


// Called every frame
void UNeonUltimateTrainMoveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
	SimulateLocation(DeltaTime);
}

void UNeonUltimateTrainMoveComponent::AsyncPhysicsTickComponent(float DeltaTime, float SimTime)
{
	Super::AsyncPhysicsTickComponent(DeltaTime, SimTime);
	SimulateLocation(DeltaTime);
}

void UNeonUltimateTrainMoveComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	FDoRepLifetimeParams RepParams;
	RepParams.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonUltimateTrainMoveComponent, ReplicateDistance,RepParams);
	RepParams.Condition = COND_InitialOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonUltimateTrainMoveComponent, TrackSpline,RepParams);
	
}

void UNeonUltimateTrainMoveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReplicatedDistanceTimerHandle);
	}
}


void UNeonUltimateTrainMoveComponent::OnRep_ReplicateDistance()
{
	if (!UKismetMathLibrary::NearlyEqual_FloatFloat(ReplicateDistance,CurrentDist,100.f))
	{
		UE_LOG(LogUltimateSkil,Warning,TEXT("UNeonUltimateTrainMoveComponent: Adjust Distance By Server,CurrentDistance= %f,ServerDistance= %f"),CurrentDist,ReplicateDistance);
		CurrentDist = ReplicateDistance;
	}
}

TArray<TObjectPtr<ANeonTrainCarriageBase>> UNeonUltimateTrainMoveComponent::GetAllTrainCarriages() const
{
	if (GetOwnerTrain())
	{
		return GetOwnerTrain()->CarriagesInstance;
	}
	return {};
}

void UNeonUltimateTrainMoveComponent::SetFollowSplineComponent(USplineComponent* InComponent)
{
	if (TrackSpline != InComponent)
	{
		TrackSpline = InComponent;
		MARK_PROPERTY_DIRTY_FROM_NAME(UNeonUltimateTrainMoveComponent,TrackSpline,InComponent);
		OnRep_TrackSpline();
	}
}

float UNeonUltimateTrainMoveComponent::GetDynamicSpacing(int32 CarriageIndex, float DistAlongSpline)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonUltimateTrainMoveComponent::GetDynamicSpacing)
	/*FVector Tangent = FVector(0.f);
	FVector UpVector = FVector(0.f);
	if (TrackSpline)
	{
		// 1. 获取轨道法线（坡度+倾斜）
		Tangent = TrackSpline->GetTangentAtDistanceAlongSpline(DistAlongSpline, ESplineCoordinateSpace::World);
		UpVector = TrackSpline->GetUpVectorAtDistanceAlongSpline(DistAlongSpline, ESplineCoordinateSpace::World);
	}

	// 2. 计算综合倾角（Pitch + Roll 的联合影响）
	float PitchAngle = FMath::RadiansToDegrees(FMath::Atan2(Tangent.Z, FMath::Sqrt(FMath::Square(Tangent.X) + FMath::Square(Tangent.Y))));
	float RollAngle = FMath::RadiansToDegrees(FMath::Atan2(UpVector.Y, FMath::Sqrt(FMath::Square(UpVector.X) + FMath::Square(UpVector.Z))));

	// 3. 获取物理参数
	float CarriageLength = CarriagesLength.IsValidIndex(CarriageIndex) ? CarriagesLength[CarriageIndex] : 4000.0f;

	// 4. 动态间距补偿公式（三维空间修正）
	float EffectiveLength = CarriageLength * FMath::Abs(FMath::Cos(FMath::DegreesToRadians(PitchAngle))) * FMath::Abs(FMath::Cos(FMath::DegreesToRadians(RollAngle)));

	return CarriageSpacing + EffectiveLength;*/
	return CarriagesLength.IsValidIndex(CarriageIndex) ? CarriagesLength[CarriageIndex] : 4000.0f;
}

float UNeonUltimateTrainMoveComponent::GetDirectionSign() const
{
	return (MovementDirection==ETrainDirection::Clockwise) ? 1.0f : -1.0f;
}

void UNeonUltimateTrainMoveComponent::SimulateLocation(float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonUltimateTrainMoveComponent::SimulateLocation)
	if (TrackSpline)
	{
		CurrentDist = CurrentDist+ (TrackSpeed * DeltaTime * MoveDirection);
	}
	
	// 根据方向计算距离增量
	if (CurrentDist < 0)
	{
		CurrentDist += SplineLength; // 逆向行驶处理
	}
	if (SplineLength>0)
	{
		CurrentDist = FMath::Fmod(CurrentDist, SplineLength);
	}
	// 更新车厢位置
	UpdateAllCarriages();
}

void UNeonUltimateTrainMoveComponent::UpdateAllCarriages()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonUltimateTrainMoveComponent::UpdateAllCarriages)
	float CumulativeOffset = 0.0f;

	//车厢从1号开始
	for (int32 Index= 0; Index<GetAllTrainCarriages().Num(); Index++)
	{	
		// 判断指针有效性
		if (!GetAllTrainCarriages()[Index])
		{
			continue;
		}
		ANeonTrainCarriageBase* TrainCarriages = GetAllTrainCarriages()[Index];
		if (!TrainCarriages)
		{
			return;
		}


		// 计算累计间距
		CumulativeOffset += GetDynamicSpacing(Index, CurrentDist);

		// 计算车厢位置, 根据顺时针与逆时针选择符号
		float CarriageDistance = CurrentDist - CumulativeOffset* MoveDirection;
		if (CarriageDistance < 0)
		{
			CarriageDistance += SplineLength; // 逆向行驶处理
		}
		if (SplineLength > 0)
		{
			CarriageDistance = FMath::Fmod(CarriageDistance, SplineLength);
		}

		// 更新车厢位置
		UpdateCarriageTransform(TrainCarriages, CarriageDistance);
	}
}

void UNeonUltimateTrainMoveComponent::UpdateCarriageTransform(ANeonTrainCarriageBase* TrainCarriages, float InCurrDist) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonUltimateTrainMoveComponent::UpdateCarriageTransform)
	if (!TrainCarriages)
	{
		return;
	}
	
	FVector Location = GetOwner()->GetActorLocation() - GetOwner()->GetActorForwardVector() * InCurrDist;
	FVector ForwardLocation = GetOwner()->GetActorForwardVector() * 100 + Location;
	if (TrackSpline)
	{
		Location = TrackSpline->GetLocationAtDistanceAlongSpline(InCurrDist, ESplineCoordinateSpace::World);
		ForwardLocation = TrackSpline->GetLocationAtDistanceAlongSpline(InCurrDist + 100 * MoveDirection, ESplineCoordinateSpace::World);
	}

	FTransform NewTransform;
	NewTransform.SetLocation(Location);
	FRotator NewRotator = FRotationMatrix::MakeFromX(ForwardLocation - Location).Rotator();
	NewTransform.SetRotation(NewRotator.Quaternion());
	TrainCarriages->SetActorTransform(NewTransform);
}


void UNeonUltimateTrainMoveComponent::UpdateReplicateCurrentMoveDistance()
{
	ReplicateDistance = CurrentDist;
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonUltimateTrainMoveComponent,ReplicateDistance,this);
}

void UNeonUltimateTrainMoveComponent::OnRep_TrackSpline()
{
	if (TrackSpline)
	{
		SplineLength = TrackSpline->GetSplineLength();
	}
}
