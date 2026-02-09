// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CollectionManagerTypes.h"
#include "Commandlets/Commandlet.h"
#include "BuildNavCommandlet.generated.h"

class FPackageSourceControlHelper;
/**
 * 
 */
UCLASS()
class UBuildNavCommandlet : public UCommandlet
{
	GENERATED_UCLASS_BODY()

public:
	// Begin UCommandlet Interface
	virtual int32 Main(const FString& Params) override;
	// End UCommandlet Interface

private:
	bool RunBuilder(const FString& InWorldPackageName);
	
	/**
	 * Executes the navigation build process for the given world and saves the results.
	 * @param World The world to build navigation for.
	 * @return True if the operation was successful, false otherwise.
	 */
	bool BuildAndSaveNavigation(UWorld* World);

	bool SaveAndCheckoutPackage(TArray<UPackage*>& PackagesToSave);

	bool SavePackages(const TArray<UPackage*>& PackagesToSave) const;

	void GetMapPackagesNames(TArray<FString>& MapPackagesNames, const FString& MapPackagesPaths);
	TArray<FString> GatherMapsFromCollection(ICollectionContainer& CollectionContainer, FName CollectionName, ECollectionShareType::Type ShareType) const;
	
public:
	float GetNavMeshVolumeZOffset() const
	{
		return NavMeshVolumeZOffset;
	}

private:
	bool bCleanBuilderPackages = false;
	float NavMeshVolumeZOffset = 100000.f;
};
