#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonSignificanceTypes.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonSignificanceProvider.generated.h"

UCLASS(Abstract)
class UNeonSignificanceProviderBase : public UNeonSignificanceProfileObjectBase
{
	GENERATED_BODY()

public:
	
};

UCLASS(Abstract)
class UNeonSignificanceEventProviderBase : public UNeonSignificanceProviderBase
{
	GENERATED_BODY()

public:
	UNeonSignificanceEventProviderBase();

	FGameplayTag EventTag;

	ENeonSignificanceEventWatchedSource EventWatchedSource;

	virtual bool Initialize(UNeonSignificanceComponent* SignificanceComponent) override;
	virtual void DeInitialize(UNeonSignificanceComponent* SignificanceComponent) override;

	void OnReceiveEvent(FGameplayTag Channel, const FNeonSignificanceData& Payload);

	virtual bool CanHandleEvent(FGameplayTag Channel, const FNeonSignificanceData& Payload) const;

	virtual void OnEvent(FGameplayTag Channel, const FNeonSignificanceData& Payload);
	
protected:
	FGameplayMessageListenerHandle EventHandle;
};

UCLASS(Abstract)
class UNeonSignificanceTickProvider : public UNeonSignificanceProviderBase
{
	GENERATED_BODY()

public:
	virtual void Tick() PURE_VIRTUAL()
};

UCLASS()
class UNeonSignificanceEventProvider : public UNeonSignificanceEventProviderBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Instanced, Category=Handler)
	TArray<TObjectPtr<UNeonSignificanceHandlerBase>> SignificanceHandlers;

	virtual bool Initialize(UNeonSignificanceComponent* SignificanceComponent) override;
	virtual void DeInitialize(UNeonSignificanceComponent* SignificanceComponent) override;
	virtual void ApplyProfile() override;
	virtual void RevertProfile() override;
};
