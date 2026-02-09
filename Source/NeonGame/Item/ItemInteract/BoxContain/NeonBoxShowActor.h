// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonBoxShowActor.generated.h"

class USceneComponent;


UCLASS()
class ANeonBoxShowActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonBoxShowActor();

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	bool GetInitialAttach();

	bool GetInitialVisible();

	void SetInitialVisible(bool bVisible);

	// 设置边缘高亮效果
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ShowEdgeHighLigh(bool bShow);

	// 打开箱子
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ShowOpenBox();

	// 显示已打开箱子状态
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ShowOpenEndBox();

	void AttachToParent(USceneComponent* Parent, const FAttachmentTransformRules& AttachmentRules, FName SocketName = NAME_None);

protected:


	UPROPERTY()
	bool bInitialAttach = false;

	UPROPERTY()
	bool bInitialVisible = false;
	
	virtual void OnRep_AttachmentReplication() override;
};
