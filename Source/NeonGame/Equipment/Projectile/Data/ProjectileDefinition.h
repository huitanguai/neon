#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ProjectileDefinition.generated.h"

/**
 * 投掷物定义类
 * 包含投掷物的基本属性和功能片段
 */
UCLASS(Blueprintable, Const)
class NEONGAME_API UProjectileDefinition : public UObject
{
	GENERATED_BODY()

public:
	UProjectileDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category=Fragments, Instanced)
	TArray<TObjectPtr<UProjectileFragment>> Fragments;
	
	UFUNCTION(BlueprintCallable)
	const UProjectileFragment* FindFragmentByClass(TSubclassOf<UProjectileFragment> FragmentClass) const;
};
