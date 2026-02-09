// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU
#include "GameplayDebuggerCategory.h"

class AActor;
class APlayerController;

class FGameplayDebuggerCategory_NeonAICharacter : public FGameplayDebuggerCategory
{
public:
	FGameplayDebuggerCategory_NeonAICharacter();

	virtual void CollectData(APlayerController* OwnerPC, AActor* DebugActor) override;
	virtual void DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext) override;

	static TSharedRef<FGameplayDebuggerCategory> MakeInstance();

protected:
	struct FRepData
	{
		FString TeamIDText;
		FString AITagText;
		int32 TypeID = 0;
		int32 AILevel = 0;
		FString SpawnTypeText;
		FString AIHandleText;
		FString AIConfigAssetName;
		FString PawnDataName;
		bool bBehaviorEnabled = false;
		bool bIsAlive = false;
		bool bIsDeathRagdoll = false;
		bool bHasFocusActor = false;
		FString FocusActorName;
		FVector FocusActorLocation = FVector::ZeroVector;
		FVector FocalPoint = FVector::ZeroVector;
		bool bIsManagedByPool = false;
		FString PoolStatus;
		uint32 PoolVersion = 0;
		bool bIsDerivedFromMassEntity = false;
		bool bHasMassLOD = false;
		int32 MassLOD = -1;
		FString ConfigSummary;

		void Serialize(FArchive& Ar);
	};

	FRepData DataPack;
};

#endif // WITH_GAMEPLAY_DEBUGGER_MENU
