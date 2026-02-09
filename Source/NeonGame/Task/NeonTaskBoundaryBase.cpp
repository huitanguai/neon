// Fill out your copyright notice in the Description page of Project Settings.

#include "Task/NeonTaskBoundaryBase.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"

// Sets default values
ANeonTaskBoundaryBase::ANeonTaskBoundaryBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;;

	RootComponent = CreateDefaultSubobject<USceneComponent>("DefaultSceneRoot");
	SplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("SplineComponent"));
	SplineComponent->SetupAttachment(RootComponent);
}

void ANeonTaskBoundaryBase::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonTaskBoundaryBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

FVector ANeonTaskBoundaryBase::FindLocationInsideSplineBoundary(const FVector& InWorldLocation, float MinOffsetDistance, float MaxOffsetDistance)
{
	// 0. 有效性检查
	if (!SplineComponent || SplineComponent->GetNumberOfSplinePoints() < 2)
	{
		// 如果样条线无效，返回原始输入位置或一个默认值
		return InWorldLocation;
	}

	// 1. 找到样条线上距离世界位置最近的点
	const float ClosestInputKey = SplineComponent->FindInputKeyClosestToWorldLocation(InWorldLocation);
	const FVector ClosestPointOnSpline = SplineComponent->GetLocationAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World);

	// 2. 确定“朝内”的方向
	// a. 获取该点的切线方向和“向上”的方向
	const FVector TangentDirection = SplineComponent->GetTangentAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World).GetSafeNormal();
	const FVector UpDirection = SplineComponent->GetUpVectorAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World).GetSafeNormal();

	// b. 通过叉乘计算出与切线垂直的法线方向（这个方向可能是朝内也可能是朝外）
	FVector PerpendicularDirection = FVector::CrossProduct(TangentDirection, UpDirection).GetSafeNormal();

	// c. 通过与“朝向样条线中心”的向量进行点乘，来判断并纠正法线的朝向，确保它指向内部
	// 我们用样条线组件的包围盒中心来近似代表整个区域的几何中心
	const FVector SplineCenter = SplineComponent->Bounds.GetBox().GetCenter();
	const FVector ToCenterDirection = (SplineCenter-ClosestPointOnSpline).GetSafeNormal();

	// 如果垂直方向和朝向中心的方向点积为负，说明它们方向相反，我们需要翻转垂直方向
	if (FVector::DotProduct(PerpendicularDirection, ToCenterDirection) < 0)
	{
		PerpendicularDirection = -PerpendicularDirection;
	}
	// 执行包围框内部的方向
	const FVector InwardDirection = PerpendicularDirection;

	// 3. 在“朝内”方向上进行随机距离的偏移
	const float RandomDistance = FMath::RandRange(MinOffsetDistance, MaxOffsetDistance);
	const FVector FinalLocation = ClosestPointOnSpline + InwardDirection*RandomDistance;

	return FinalLocation;
}