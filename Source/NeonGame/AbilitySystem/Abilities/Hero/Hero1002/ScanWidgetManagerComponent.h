// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonScanData.h"
#include "ScanWidgetManagerComponent.generated.h"

class UUserWidget;
class ANeonCharacterBase;

// The class for Hero 1002 scan ability and homing missle
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UScanWidgetManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UScanWidgetManagerComponent();

public:	
	// Create Widgets to targets and add to the map, target actor should be ANeonCharacterBase
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void AddWidgetsToTargets(const TSet<AActor*>& TargetActors, EScanType ScanType, TSubclassOf<UUserWidget> WidgetClass, FName BoneName = NAME_None);
	
	// Remove widgets based on the TargetWidgetMap
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void RemoveWidgetsFromTargets(const TSet<AActor*>& TargetActors, EScanType ScanType);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UUserWidget* CreateWidgetEvent(const AActor* Target, TSubclassOf<UUserWidget> WidgetClass);

	UFUNCTION(BlueprintCallable)
	void AttachWidgetComponentToTarget(TSubclassOf<UUserWidget> WidgetClass, AActor* TargetActor, EScanType ScanType, FName BoneName = NAME_None);

protected:
	// 储存名字和数据！！
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TObjectPtr<UDataTable> NeonScanDataTable;

	UPROPERTY(BlueprintReadWrite)
	TMap<TSubclassOf<ANeonCharacterBase>, FNeonScanData> ScanDataMap;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TObjectPtr<UXiaoYuAbilityConfig> AbilityConfig;

protected:
	TMap<TObjectPtr<AActor>, TWeakObjectPtr<UUserWidget>> WeakScanTargetWidgetMap;

	TMap<TObjectPtr<AActor>, TWeakObjectPtr<UUserWidget>> HomingMissileTargetWidgetMap;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;

	TMap<TObjectPtr<AActor>, TWeakObjectPtr<UUserWidget>>& GetWidgetMap(EScanType ScanType)
	{
		if (ScanType == EScanType::WeakScan)
		{
			return WeakScanTargetWidgetMap;
		}
		
		return HomingMissileTargetWidgetMap;
	}

	// Create a widget in AS, Screen position is the normal scan position. CenterPositionOffset is the offset between center and SocketPosition. SocketPosition + Offset = Center Position
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	void UpdateWidgetScreenPosition_AS(FVector2D SocketScreenPosition, FVector2D CenterPositionOffset, UUserWidget* Widget, bool bIsNormalScanActive);

	UPROPERTY(BlueprintReadOnly)
	bool bNormalScanActive = false;

	// Return true if the target center is in viewport
	UFUNCTION(BlueprintCallable)
	bool GetScreenPositions(AActor* TargetActor, FVector2D& OutCenter, FVector2D& OutSocket);

private:
	// Remove destroyed widget during updating
	void UpdateWidgetScreenPosition(AActor* TargetActor, EScanType ScanType);

	void SetWidgetPositionFromTarget(AActor* TargetActor, UUserWidget* Widget);

	void RemoveTargetFromMap(AActor* Target, TMap<TObjectPtr<AActor>, TWeakObjectPtr<UUserWidget>>& SocketMap);
	
	void UpdateWidgets(EScanType Type);


public:
	// Client only, used when normal scan state changes
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void SetNormalScanActive(bool bIsNormalScanActive);

	
};




