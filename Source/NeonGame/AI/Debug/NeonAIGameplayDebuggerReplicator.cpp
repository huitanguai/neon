#include "NeonAIGameplayDebuggerReplicator.h"

#include "NeonAIDebugSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

ANeonAIGameplayDebuggerReplicator::ANeonAIGameplayDebuggerReplicator()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void ANeonAIGameplayDebuggerReplicator::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	check(World);
	const ENetMode NetMode = World->GetNetMode();
	bIsLocal = (NetMode != NM_DedicatedServer);
	NextCollectTime = CollectDataInterval;
}

void ANeonAIGameplayDebuggerReplicator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	SetReplicatorOwner(nullptr);
}

void ANeonAIGameplayDebuggerReplicator::TickActor(float DeltaTime, enum ELevelTick TickType,
	FActorTickFunction& ThisTickFunction)
{
	Super::TickActor(DeltaTime, TickType, ThisTickFunction);
	if (OwnerPC)
	{
		CollectCategoryData(DeltaTime);
	}
}

UNetConnection* ANeonAIGameplayDebuggerReplicator::GetNetConnection() const
{
	return IsValid(OwnerPC) ? OwnerPC->GetNetConnection() : nullptr;
}

bool ANeonAIGameplayDebuggerReplicator::IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget,
	const FVector& SrcLocation) const
{
	return RealViewer == OwnerPC;
}

void ANeonAIGameplayDebuggerReplicator::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, OwnerPC);
	DOREPLIFETIME(ThisClass, DebugActor);
}

void ANeonAIGameplayDebuggerReplicator::SetDebugActor(AActor* InActor)
{
	if (!bIsLocal)
	{
		DebugActor = InActor;
	}
	else
	{
		ServerSetDebugActor(InActor);
	}
}

void ANeonAIGameplayDebuggerReplicator::SetReplicatorOwner(APlayerController* InPlayerController)
{
	OwnerPC = InPlayerController;
}

APlayerController* ANeonAIGameplayDebuggerReplicator::GetReplicatorOwner() const
{
	return OwnerPC;
}

void ANeonAIGameplayDebuggerReplicator::CollectCategoryData(float DeltaTime, bool bForce)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		return;
	}

	if (!IsValid(DebugActor))
	{
		return;
	}
	NextCollectTime -= DeltaTime;
	if (NextCollectTime > 0.f)
	{
		return;
	}

	NextCollectTime = CollectDataInterval;
	FString SendBuffer;
	if (UNeonAIDebugSubsystem* AIDebugSubsystem = GetWorld()->GetSubsystem<UNeonAIDebugSubsystem>())
	{
		AIDebugSubsystem->CollectDSActorDataInfo(DebugActor, SendBuffer);
		if (!SendBuffer.IsEmpty())
		{
			TArray<FString> DataSections = SplitStringByLength(SendBuffer, 1024);
			for (int32 SectionIndex = 0; SectionIndex < DataSections.Num(); SectionIndex++)
			{
				ClientDataPackPacket(DebugActor->GetName(), DataSections[SectionIndex], SectionIndex, DataSections.Num());
			}
		}
	}
}

TArray<FString> ANeonAIGameplayDebuggerReplicator::SplitStringByLength(const FString& InputString, int32 Length)
{
	TArray<FString> Sections;
	int32 StartIndex = 0;
	while (StartIndex < InputString.Len())
	{
		int32 EndIndex = FMath::Min(StartIndex + Length, InputString.Len());
		Sections.Add(InputString.Mid(StartIndex, EndIndex - StartIndex));
		StartIndex = EndIndex;
	}
	return Sections;
}

void ANeonAIGameplayDebuggerReplicator::OnRep_OwnerPC()
{
	if (UNeonAIDebugSubsystem* AIDebugSubsystem = GetWorld()->GetSubsystem<UNeonAIDebugSubsystem>())
	{
		AIDebugSubsystem->SetClientGameplayDebuggerReplicator(this);
	}
}

void ANeonAIGameplayDebuggerReplicator::OnRep_DebugActor()
{
}

void ANeonAIGameplayDebuggerReplicator::ClientDataPackPacket_Implementation(const FString& ActorName,
                                                                          const FString& DSDataInfo, int32 SectionIndex, int32 TotalSectionNum)
{
	if (UNeonAIDebugSubsystem* AIDebugSubsystem = GetWorld()->GetSubsystem<UNeonAIDebugSubsystem>())
	{
		AIDebugSubsystem->OnReceiveDSActorInfo(ActorName, DSDataInfo, SectionIndex, TotalSectionNum);
	}
}

void ANeonAIGameplayDebuggerReplicator::ServerSetDebugActor_Implementation(AActor* InActor)
{
	SetDebugActor(InActor);
}

bool ANeonAIGameplayDebuggerReplicator::ServerSetDebugActor_Validate(AActor* InActor)
{
	return true;
}
