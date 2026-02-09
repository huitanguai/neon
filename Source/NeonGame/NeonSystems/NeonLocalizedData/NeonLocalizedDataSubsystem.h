

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "NeonLocalizedDataSubsystem.generated.h"

// UCLASS(abstract, Blueprintable, BlueprintType, MinimalAPI)
// class UNeonLocalDataBase : public UObject
// {
// 	GENERATED_BODY()
// public:
// 	FString SaveTime;
// };

UCLASS(Abstract)
class NEONGAME_API UNeonLocalizedDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UNeonLocalizedDataSubsystem() { }
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnAngelScriptInit();
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnAngelScriptDeInit();
	
	UFUNCTION(BlueprintCallable)
	bool EnsureDirectoryExists(const FString& Directory);
	
	// UFUNCTION(BlueprintCallable)
	// bool LoadJson(UNeonLocalDataBase* OutData, const FString& JsonFileName);
	//
	// UFUNCTION(BlueprintCallable)
	// bool SaveJson(const UNeonLocalDataBase* InData, const FString& JsonFileName);
	
	// UFUNCTION(ScriptCallable)
	// static void StaticTest(){}
	
	static void SaveLargeJsonAsync(const TSharedPtr<class FJsonObject>& JsonObject, const FString& FilePath);
};
