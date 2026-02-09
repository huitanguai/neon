// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonPropertyFunctionLibrary.generated.h"

UCLASS(Blueprintable)
class NEONGAME_API UNeonPropertyFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float NewValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, UPARAM(ref) float& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool GetBlueprintAssetFloatProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, UPARAM(ref) float& OutValue);
	//---------------
	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorBoolProperty(AActor* TargetActor, const FName& PropertyName, bool NewValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorBoolProperty(AActor* TargetActor, const FName& PropertyName, bool& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetBlueprintAssetBoolProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, UPARAM(ref) bool& OutValue);

	//---------------
	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorVectorProperty(AActor* TargetActor, const FName& PropertyName, const FVector& NewValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorVectorProperty(AActor* TargetActor, const FName& PropertyName, FVector& OutValue);

	//---------------
	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorVector2DProperty(AActor* TargetActor, const FName& PropertyName, const FVector2D& NewValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorVector2DProperty(AActor* TargetActor, const FName& PropertyName, FVector2D& OutValue);

	//---------------
	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool SetActorLinearColorProperty(AActor* TargetActor, const FName& PropertyName, const FLinearColor& NewValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetActorLinearColorProperty(AActor* TargetActor, const FName& PropertyName, UPARAM(ref) FLinearColor& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Actor Properties", meta = (DefaultToSelf = "TargetActor"))
	static bool GetBlueprintAssetLinearColorProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, UPARAM(ref) FLinearColor& OutValue);

	//---------------
	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static bool GetBlueprintVariablesFromAsset(UBlueprint* BlueprintAsset, UPARAM(ref) TArray<FString>& OutNames, UPARAM(ref) TArray<FString>& OutTypes);

	UFUNCTION(BlueprintCallable, Category = "Neon|PCG", meta = (DefaultToSelf = "TargetActor"))
	static void PrintAllActorPropertyNames(AActor* TargetActor, bool bOnlyBlueprintVisible = false);
};