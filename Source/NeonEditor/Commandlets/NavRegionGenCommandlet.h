// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "CollectionManagerTypes.h"
#include "NavRegionGenCommandlet.generated.h"

/**
 * 构建主导航面的CMD
 */
UCLASS()
class NEONEDITOR_API UNavRegionGenCommandlet : public UCommandlet
{
	GENERATED_BODY()
	
public:
	UNavRegionGenCommandlet();

	virtual int32 Main(const FString& Params) override;
private:
	bool RunBuilder(const FString& InWorldPackageName);

	void GetMapPackagesNames(TArray<FString>& MapPackagesNames, const FString& MapPackagesPaths);
	TArray<FString> GatherMapsFromCollection(ICollectionContainer& CollectionContainer, FName CollectionName, ECollectionShareType::Type ShareType) const;
	bool BuildAndSaveNavigationRegion(UWorld* World);
	bool SaveAndCheckoutPackage(TArray<UPackage*>& PackagesToSave);
	bool SavePackages(const TArray<UPackage*>& PackagesToSave) const;
private:
	bool bCleanBuilderPackages = false;
	float NavMeshVolumeZOffset = 100000.f;
};
