#pragma once

#include "SkeletalMeshMaxInfluenceCheck.generated.h"

UCLASS()
class USkeletalMeshMaxInfluenceCheck : public UObject
{

	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintCallable)
	static void CheckVerticesExceedingFourInfluences(const USkeletalMesh* SkeletalMesh, int32 LODIndex = 0, int32 MaxInfluence = 4);
	
};
