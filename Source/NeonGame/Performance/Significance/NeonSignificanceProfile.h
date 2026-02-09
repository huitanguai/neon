#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NeonSignificanceProfile.generated.h"

struct FNeonSignificanceRuntimeContext;
class UNeonSignificanceComponent;
class UNeonSignificanceProfileObjectBase;

UCLASS()
class  UNeonSignificanceProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Instanced, Category=Handler)
	TSet<TObjectPtr<UNeonSignificanceProfileObjectBase>> SignificanceProfileObjects;
};

UCLASS()
class UNeonSignificanceProfileGroup : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly)
	FName DefaultProfile;

	UPROPERTY(EditDefaultsOnly)
	TMap<FName, TObjectPtr<UNeonSignificanceProfile>> ProfileGroup;

	bool InitializeProfile(UNeonSignificanceComponent* Owner, FNeonSignificanceRuntimeContext& RuntimeContext) const;
	void DeInitializeProfile(FNeonSignificanceRuntimeContext& RuntimeContext) const;

	bool ApplyProfile(const FName& NewProfileName, FNeonSignificanceRuntimeContext& RuntimeContext) const;
};
