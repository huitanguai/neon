// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "NeonGameplayMessageStructType.generated.h"

class AActor;

USTRUCT(BlueprintType)
struct FNeonMessageWithBool
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	FGameplayTag Channel;

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	TObjectPtr<AActor> Instigator;

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	bool bFlag;
};

USTRUCT(BlueprintType)
struct FNeonAbilityChargeChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	FGameplayTag Channel;
	
	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	int32 NewChargeCount = 0;
};

USTRUCT(BlueprintType)
struct FNeonAbilityActivateFailedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category =Gameplay)
	FGameplayTag Channel;

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	FString FailedTips;
};

class UUserWidget;
USTRUCT(BlueprintType)
struct FNeonStatusMonitorChangeMessageData
{
	GENERATED_BODY()
public:
	//True Open， false Close。
	UPROPERTY(BlueprintReadWrite)
	bool IsOpen;
	UPROPERTY(BlueprintReadWrite)
	FText Title;
	UPROPERTY(BlueprintReadWrite)
	TSubclassOf<UUserWidget> ContentWidgetClass;
	UPROPERTY(BlueprintReadWrite)
	bool CloseByContentTrigger;
		
};

USTRUCT(BlueprintType)
struct FNeonStatusMonitorUpdateTitleStringMessageData
{
	GENERATED_BODY()
public:
	//True Open， false Close。
	UPROPERTY(BlueprintReadWrite)
	FText TitleString;
};

USTRUCT(BlueprintType)
struct FNeonThrowUltBeaconMessage
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	TObjectPtr<AActor> Instigator;
	
	UPROPERTY(BlueprintReadWrite, Category=Gameplay)
	int64 PlayerUID;
};