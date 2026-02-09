// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAnimNotifyState_AkEvent.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "NeonMusicSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

// TMap<FNeonAnimNotifyState_SaveAkEventIDKey, int32> UNeonAnimNotifyState_AkEvent::SaveAkEventIDs;

UNeonAnimNotifyState_AkEvent::UNeonAnimNotifyState_AkEvent()
{
	bFollow = true;
	bUseStopAkEvent = true;
}

void UNeonAnimNotifyState_AkEvent::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (MeshComp->GetOwner() == nullptr)
	{
		return;
	}

	if (MeshComp->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	
	if (bFollow)
	{
		bool bComponentCreated = false;
		UAkComponent* AKComponent = UAkGameplayStatics::GetOrCreateAkComponent(MeshComp, bComponentCreated, AttachName);

		if (!IsValid(AKComponent))
		{
			UE_LOG(LogNeonMusic, Warning, TEXT("UNeonAnimNotifyState_AKEvent::NotifyBegin AKComponent is invalid!"));
			return;
		}

		const int32 AKEventID = AKComponent->PostAkEvent(PlayAkEvent, 0);

		if (!bUseStopAkEvent)
		{
			FNeonAnimNotifyState_SaveAkEventIDKey SaveAkEventID(MeshComp->GetUniqueID(), GetUniqueID());
			SaveAkEventIDs.Add(SaveAkEventID, AKEventID);
		}
	}
	else
	{
		const int32 AKEventID = UAkGameplayStatics::PostEventAtLocation(PlayAkEvent, MeshComp->GetComponentLocation(), FRotator::ZeroRotator, MeshComp);

		if (!bUseStopAkEvent)
		{
			FNeonAnimNotifyState_SaveAkEventIDKey SaveAkEventID(MeshComp->GetUniqueID(), GetUniqueID());
			SaveAkEventIDs.Add(SaveAkEventID, AKEventID);
		}
	}
	
	// UKismetSystemLibrary::PrintString(
	// 	MeshComp,
	// 	FString::Printf(TEXT("%s NotifyBegin SaveAkEventIDs.Num() %d"), *GetName(), SaveAkEventIDs.Num()));
}

void UNeonAnimNotifyState_AkEvent::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	if (MeshComp->GetOwner() == nullptr)
	{
		return;
	}

	if (MeshComp->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (bUseStopAkEvent)
	{
		if (bFollow)
		{
			bool bComponentCreated = false;
			UAkComponent* AKComponent = UAkGameplayStatics::GetOrCreateAkComponent(MeshComp, bComponentCreated, AttachName);

			if (!IsValid(AKComponent))
			{
				UE_LOG(LogNeonMusic, Warning, TEXT("UNeonAnimNotifyState_AKEvent::NotifyEnd AKComponent is invalid!"));
				return;
			}

			AKComponent->PostAkEvent(StopAkEvent, 0);
		}
		else
		{
			UAkGameplayStatics::PostEventAtLocation(StopAkEvent, MeshComp->GetComponentLocation(), FRotator::ZeroRotator, MeshComp);
		}
	}
	else
	{
		FNeonAnimNotifyState_SaveAkEventIDKey SaveAkEventID(MeshComp->GetUniqueID(), GetUniqueID());
		if (int32* AkEventIDPtr = SaveAkEventIDs.Find(SaveAkEventID))
		{
			UNeonBlueprintFunctionLibrary::StopSoundEvent(*AkEventIDPtr);
			SaveAkEventIDs.Remove(SaveAkEventID);
		}

		// UKismetSystemLibrary::PrintString(
		// 	MeshComp,
		// 	FString::Printf(TEXT("%s NotifyEnd SaveAkEventIDs.Num() %d"), *GetName(), SaveAkEventIDs.Num()));
	}

}
