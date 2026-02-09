// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameplayDebuggerCategory_NeonAICharacter.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "AI/Character/NeonAICharacter.h"
#include "AI/NeonAICommon.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "AI/Data/NeonAIPawnDataAsset.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

FGameplayDebuggerCategory_NeonAICharacter::FGameplayDebuggerCategory_NeonAICharacter()
{
	bShowOnlyWithDebugActor = false;
	SetDataPackReplication<FRepData>(&DataPack);
}

TSharedRef<FGameplayDebuggerCategory> FGameplayDebuggerCategory_NeonAICharacter::MakeInstance()
{
	return MakeShared<FGameplayDebuggerCategory_NeonAICharacter>();
}

void FGameplayDebuggerCategory_NeonAICharacter::FRepData::Serialize(FArchive& Ar)
{
	Ar << TeamIDText;
	Ar << AITagText;
	Ar << TypeID;
	Ar << AILevel;
	Ar << SpawnTypeText;
	Ar << AIHandleText;
	Ar << AIConfigAssetName;
	Ar << PawnDataName;
	Ar << bBehaviorEnabled;
	Ar << bIsAlive;
	Ar << bIsDeathRagdoll;
	Ar << bHasFocusActor;
	Ar << FocusActorName;
	Ar << FocusActorLocation;
	Ar << FocalPoint;
	Ar << bIsManagedByPool;
	Ar << PoolStatus;
	Ar << PoolVersion;
	Ar << bIsDerivedFromMassEntity;
	Ar << bHasMassLOD;
	Ar << MassLOD;
	Ar << ConfigSummary;
}

void FGameplayDebuggerCategory_NeonAICharacter::CollectData(APlayerController* OwnerPC, AActor* DebugActor)
{
	DataPack = FRepData();
	
	const ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(DebugActor);
	if (!IsValid(NeonAICharacter))
	{
		return;
	}

	DataPack.TeamIDText = FString::FromInt(NeonAICharacter->GetGenericTeamId().GetId());
	DataPack.AITagText = NeonAICharacter->GetAITag().ToString();
	DataPack.TypeID = NeonAICharacter->GetTypeID();
	DataPack.AILevel = NeonAICharacter->GetAILevel();
	DataPack.SpawnTypeText = StaticEnum<ENeonAISpawnType>()->GetNameStringByValue(static_cast<int64>(NeonAICharacter->GetSpawnType()));
	DataPack.AIHandleText = NeonAICharacter->GetAIHandle().ToString();

	if (const UNeonAIConfigAsset* ConfigAsset = NeonAICharacter->GetAIConfigAsset())
	{
		DataPack.AIConfigAssetName = ConfigAsset->GetPathName();
	}
	else
	{
		DataPack.AIConfigAssetName = TEXT("None");
	}

	if (const UNeonAIPawnData* PawnData = NeonAICharacter->GetAIPawnData())
	{
		DataPack.PawnDataName = PawnData->GetPathName();
	}
	else
	{
		DataPack.PawnDataName = TEXT("None");
	}

	DataPack.bBehaviorEnabled = NeonAICharacter->IsBehaviorEnable();
	DataPack.bIsAlive = NeonAICharacter->IsAlive();
	DataPack.bIsDeathRagdoll = NeonAICharacter->IsDeathRagdoll();

	const AActor* FocusActor = NeonAICharacter->GetGameplayFocusActor();
	DataPack.bHasFocusActor = IsValid(FocusActor);
	DataPack.FocusActorName = DataPack.bHasFocusActor ? FocusActor->GetName() : TEXT("None");
	DataPack.FocusActorLocation = DataPack.bHasFocusActor ? FocusActor->GetActorLocation() : FVector::ZeroVector;
	DataPack.FocalPoint = NeonAICharacter->GetGameplayFocalPoint();

	DataPack.bIsManagedByPool = NeonAICharacter->IsManagedByPool();
	DataPack.PoolStatus = StaticEnum<ENeonActorPoolElementStatus>()->GetNameStringByValue(static_cast<int64>(NeonAICharacter->GetElementStatus()));
	DataPack.PoolVersion = NeonAICharacter->GetBusyVersion();

	DataPack.bIsDerivedFromMassEntity = NeonAICharacter->IsDerivedFromMassEntity();
	DataPack.bHasMassLOD = NeonAICharacter->HasMassLOD();
	DataPack.MassLOD = NeonAICharacter->GetMassLOD();

	DataPack.ConfigSummary = NeonAICharacter->GetAICharacterConfig().GetDebugString();
}

void FGameplayDebuggerCategory_NeonAICharacter::DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext)
{
	const ANeonAICharacter* LocalCharacter = Cast<ANeonAICharacter>(FindLocalDebugActor());
	const bool bHasLocalCharacter = IsValid(LocalCharacter);
	if (!bHasLocalCharacter)
	{
		CanvasContext.Printf(TEXT("{red}未选中NeonAICharacter"));
		return;
	}

	const auto GetBoolColor = [](bool bValue) -> const TCHAR*
	{
		return bValue ? TEXT("green") : TEXT("red");
	};
	
	CanvasContext.Printf(TEXT("Team: {yellow}%s {white}Tag: {yellow}%s {white}Type: {yellow}%d {white}Level: {yellow}%d {white}Spawn: {yellow}%s"),
		*DataPack.TeamIDText, *DataPack.AITagText, DataPack.TypeID, DataPack.AILevel, *DataPack.SpawnTypeText);
	CanvasContext.Printf(TEXT("ConfigAsset: {yellow}%s"), *DataPack.AIConfigAssetName);
	CanvasContext.Printf(TEXT("PawnData: {yellow}%s {white}AIHandle: {yellow}%s"), *DataPack.PawnDataName, *DataPack.AIHandleText);

	const bool bLocalBehavior = bHasLocalCharacter ? LocalCharacter->IsBehaviorEnable() : false;
	const bool bLocalAlive = bHasLocalCharacter ? LocalCharacter->IsAlive() : false;
	const bool bLocalDeathRagdoll = bHasLocalCharacter ? LocalCharacter->IsDeathRagdoll() : false;

	CanvasContext.Printf(TEXT("Behavior: {%s}%s {white}| Client: {%s}%s"),
		GetBoolColor(DataPack.bBehaviorEnabled), DataPack.bBehaviorEnabled ? TEXT("Enabled") : TEXT("Disabled"),
		bHasLocalCharacter ? GetBoolColor(bLocalBehavior) : TEXT("white"),
		bHasLocalCharacter ? (bLocalBehavior ? TEXT("Enabled") : TEXT("Disabled")) : TEXT("N/A"));

	CanvasContext.Printf(TEXT("Alive: {%s}%s {white}| Client: {%s}%s"),
		GetBoolColor(DataPack.bIsAlive), DataPack.bIsAlive ? TEXT("True") : TEXT("False"),
		bHasLocalCharacter ? GetBoolColor(bLocalAlive) : TEXT("white"),
		bHasLocalCharacter ? (bLocalAlive ? TEXT("True") : TEXT("False")) : TEXT("N/A"));

	CanvasContext.Printf(TEXT("DeathRagdoll: {%s}%s {white}| Client: {%s}%s"),
		GetBoolColor(DataPack.bIsDeathRagdoll), DataPack.bIsDeathRagdoll ? TEXT("True") : TEXT("False"),
		bHasLocalCharacter ? GetBoolColor(bLocalDeathRagdoll) : TEXT("white"),
		bHasLocalCharacter ? (bLocalDeathRagdoll ? TEXT("True") : TEXT("False")) : TEXT("N/A"));

	const FString LocalGait = bHasLocalCharacter ? LocalCharacter->GetCurrentGaitGameplayTag().ToString() : TEXT("N/A");
	const FString LocalRotationMode = bHasLocalCharacter ? LocalCharacter->GetCurrentRotationModeGameplayTag().ToString() : TEXT("N/A");
	const FString LocalStance = bHasLocalCharacter ? LocalCharacter->GetCurrentStanceGameplayTag().ToString() : TEXT("N/A");

	const FString LocalFocusName = bHasLocalCharacter && LocalCharacter->GetGameplayFocusActor() ? LocalCharacter->GetGameplayFocusActor()->GetName() : TEXT("None");
	const FVector LocalFocusLoc = bHasLocalCharacter && LocalCharacter->GetGameplayFocusActor() ? LocalCharacter->GetGameplayFocusActor()->GetActorLocation() : FVector::ZeroVector;
	const FVector LocalFocalPoint = bHasLocalCharacter && FAISystem::IsValidLocation(LocalCharacter->GetGameplayFocalPoint()) ? LocalCharacter->GetGameplayFocalPoint() : FVector::ZeroVector;

	CanvasContext.Printf(TEXT("Focus(Server): {yellow}%s {white}Loc: {yellow}(%.1f, %.1f, %.1f)"),
		*DataPack.FocusActorName, DataPack.FocusActorLocation.X, DataPack.FocusActorLocation.Y, DataPack.FocusActorLocation.Z);
	CanvasContext.Printf(TEXT("Focus(Client): {yellow}%s {white}Loc: {yellow}(%.1f, %.1f, %.1f)"),
		*LocalFocusName, LocalFocusLoc.X, LocalFocusLoc.Y, LocalFocusLoc.Z);
	CanvasContext.Printf(TEXT("FocalPoint(Srv/Cl): {yellow}(%.1f, %.1f, %.1f) {white}| {yellow}(%.1f, %.1f, %.1f)"),
		DataPack.FocalPoint.X, DataPack.FocalPoint.Y, DataPack.FocalPoint.Z,
		LocalFocalPoint.X, LocalFocalPoint.Y, LocalFocalPoint.Z);

	CanvasContext.Printf(TEXT("Pooling: {%s}%s {white}Status: {yellow}%s {white}Version: {yellow}%u"),
		GetBoolColor(DataPack.bIsManagedByPool), DataPack.bIsManagedByPool ? TEXT("Managed") : TEXT("NotManaged"),
		*DataPack.PoolStatus, DataPack.PoolVersion);

	const FString MassLODText = DataPack.bHasMassLOD ? FString::FromInt(DataPack.MassLOD) : TEXT("N/A");
	CanvasContext.Printf(TEXT("Mass: {yellow}%s {white}LOD: {yellow}%s"),
		DataPack.bIsDerivedFromMassEntity ? TEXT("DerivedFromMassEntity") : TEXT("Standalone"),
		*MassLODText);

	if (!DataPack.ConfigSummary.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}---- Config(Server) ----"));
		TArray<FString> Lines;
		DataPack.ConfigSummary.ParseIntoArrayLines(Lines);
		for (const FString& Line : Lines)
		{
			if (!Line.IsEmpty())
			{
				CanvasContext.Printf(TEXT("{yellow}%s"), *Line);
			}
		}
	}

	if (bHasLocalCharacter)
	{
		const FString LocalConfigSummary = LocalCharacter->GetAICharacterConfig().GetDebugString();
		if (!LocalConfigSummary.IsEmpty() && LocalConfigSummary != DataPack.ConfigSummary)
		{
			CanvasContext.Printf(TEXT("{white}---- Config(Client) ----"));
			TArray<FString> LocalLines;
			LocalConfigSummary.ParseIntoArrayLines(LocalLines);
			for (const FString& Line : LocalLines)
			{
				if (!Line.IsEmpty())
				{
					CanvasContext.Printf(TEXT("{yellow}%s"), *Line);
				}
			}
		}
	}
}

#endif // WITH_GAMEPLAY_DEBUGGER_MENU
