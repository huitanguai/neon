// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "NeonUltimateTrainMoveComponent.generated.h"

class USplineComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonUltimateTrainMoveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UNeonUltimateTrainMoveComponent();
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void AsyncPhysicsTickComponent(float DeltaTime, float SimTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	
	UFUNCTION(BlueprintCallable)
	void SetFollowSplineComponent(USplineComponent* InComponent);

	// 位置模拟
	void SimulateLocation(float DeltaTime);
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void OnRep_ReplicateDistance();
	
	UFUNCTION(BlueprintPure)
	ANeonTrainBase* GetOwnerTrain()const
	{
		return Cast<ANeonTrainBase>(GetOwner());
	}
	
	TArray<TObjectPtr<ANeonTrainCarriageBase>> GetAllTrainCarriages()const;
private:
	/** 获取车厢动态间隔 */
	float GetDynamicSpacing(int32 CarriageIndex, float DistAlongSpline);

	// 根据运行方向返回叠加符号
	float GetDirectionSign() const;



	// 更新车厢位置
	void UpdateAllCarriages();
	
	void UpdateCarriageTransform(ANeonTrainCarriageBase* TrainCarriages, float InCurrDist) const;
	
	UFUNCTION()
	void UpdateReplicateCurrentMoveDistance();
	
	UFUNCTION()
	void OnRep_TrackSpline();
public:
	// 火车移动速度, cm/s
	UPROPERTY(EditAnywhere, Category = "Config|Movement")
	float TrackSpeed = 1000.0f;

	// 车厢间距
	UPROPERTY(EditAnywhere, Category = "Config|Movement")
	float CarriageSpacing = 500.0f;

	// 车厢长度, 0号索引为车头
	UPROPERTY(EditAnywhere, Category = "Config|Base")
	TArray<float> CarriagesLength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Base")
	ETrainDirection MovementDirection = ETrainDirection::Clockwise;
protected:
	// 当前火车头距离样条线起点的距离
	UPROPERTY(Transient)
	float CurrentDist = 0.0f;
	UPROPERTY(Transient)
	float MoveDirection = 1.f;
	UPROPERTY(Transient)
	float SplineLength = 1.f;
	
	
	UPROPERTY(ReplicatedUsing=OnRep_ReplicateDistance)
	float ReplicateDistance = 0.0f;
	
	// 轨道Spline样条线组件
	UPROPERTY(ReplicatedUsing = OnRep_TrackSpline)
	TObjectPtr<USplineComponent> TrackSpline;
	
	UPROPERTY()
	FTimerHandle ReplicatedDistanceTimerHandle;
};
