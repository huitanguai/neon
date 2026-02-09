#pragma once

#include <GameFramework/Actor.h>
#include <imgui.h>
#include "NeonAIDebugImGui.generated.h"

UCLASS()
class ANeonAIImGuiActorBase : public AActor
{
	GENERATED_BODY()

public:
	ANeonAIImGuiActorBase()
	{
		PrimaryActorTick.bCanEverTick = true;
	}

	virtual void Tick(float DeltaSeconds) override;
	
};

UCLASS(Abstract)
class UNeonDebugImGuiBase : public UObject
{
	GENERATED_BODY()

public:
	virtual void Initialize() {}
	virtual void Deinitialize() {}
	virtual void DrawImGui() {}
	virtual void Tick(UWorld* InWorld, float DeltaSeconds) {}
};

UCLASS()
class UNeonActorDebugImGui : public UNeonDebugImGuiBase
{
	GENERATED_BODY()

public:
	static FString GetNetModeString(ENetMode InMode);

	static FNetworkGUID GetActorNetGUID(TWeakObjectPtr<AActor> InActor);

	static float GetDistanceToLocalPlayerCamera(TWeakObjectPtr<AActor> InActor);
	
	virtual void DrawClientActorData(TWeakObjectPtr<AActor> InActor);

	virtual void GetDSActorData(TWeakObjectPtr<AActor> InActor, FString& OutData);

	// Optional extra tabs content per-actor; default no-op
	virtual void DrawActorExtraTabs(TWeakObjectPtr<AActor> InActor) {}

	// Advanced: class-specific dynamic tabs API
	virtual void GetCustomTabNames(TArray<FName>& OutTabs) {}
	virtual void DrawCustomTab(const FName& TabName, TWeakObjectPtr<AActor> InActor) {}
	
};

// 目前只能显示当前的buff信息
UCLASS()
class UNeonCharacterDebugImGui : public UNeonActorDebugImGui
{
	GENERATED_BODY()

public:
	// virtual void DrawClientActorData(TWeakObjectPtr<AActor> InActor) override;

	virtual void GetCustomTabNames(TArray<FName>& OutTabs) override;

	virtual void DrawCustomTab(const FName& TabName, TWeakObjectPtr<AActor> InActor) override;

	// virtual void GetDSActorData(TWeakObjectPtr<AActor> InActor, FString& OutData) override;
	
protected:
	void DrawBuffTab(TWeakObjectPtr<AActor> InActor);
};

UCLASS()
class UNeonAICharacterDebugImGui : public UNeonCharacterDebugImGui
{
	GENERATED_BODY()

public:
	virtual void DrawClientActorData(TWeakObjectPtr<AActor> InActor) override;

	virtual void GetCustomTabNames(TArray<FName>& OutTabs) override;

	virtual void DrawCustomTab(const FName& TabName, TWeakObjectPtr<AActor> InActor) override;

	virtual void GetDSActorData(TWeakObjectPtr<AActor> InActor, FString& OutData) override;

protected:
	void DrawStateTab(TWeakObjectPtr<AActor> InActor);

	void DrawAbilityTab(TWeakObjectPtr<AActor> InActor);

	void DrawAnimTab(TWeakObjectPtr<AActor> InActor);
};
