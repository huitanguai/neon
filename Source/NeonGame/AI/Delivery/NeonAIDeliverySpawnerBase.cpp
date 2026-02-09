#include "NeonAIDeliverySpawnerBase.h"
#include "Tools/NeonLogSetting.h"

UNeonAIDeliverySpawnerBase::UNeonAIDeliverySpawnerBase(const FObjectInitializer& ObjectInitializer)
{
	
}

void UNeonAIDeliverySpawnerBase::Initialize(UNeonAISpawnerSubsystemBase* DeliverySubsystem)
{
	CachedDeliverySubsystem = Cast<UNeonAIDeliverySubsystem>(DeliverySubsystem);
	Super::Initialize(DeliverySubsystem);
}

void UNeonAIDeliverySpawnerBase::Reset()
{
	Super::Reset();
	CachedDeliverySubsystem = nullptr;
}

bool UNeonAIDeliverySpawnerBase::GenerateLocation_Async_Implementation()
{
	NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("UNeonAIDeliverySpawnerBase::GenerateLocation_Async not implemented"))
	return false;
}

bool UNeonAIDeliverySpawnerBase::GenerateLocation_Sync_Implementation(const float DeltaTime)
{
	return false;
}

void UNeonAIDeliverySpawnerBase::ProcessSpawning_Implementation(const float DeltaTime)
{
	Super::ProcessSpawning_Implementation(DeltaTime);
}

UNeonAIDeliverySpawner_General::UNeonAIDeliverySpawner_General(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bUseCustomSeed = false;
	bPriorityPointInFront = true;
	bUseCurveGenerateActorCount = false;
}

int32 UNeonAIDeliverySpawner_General::GetMaxGenerateActorCount(const UNeonAIDeliverySubsystem* DeliverySubsystem, const float Scale) const
{
	return GenerateActorCount;
}

int32 UNeonAIDeliverySpawner_General::CalcGeneratedCount(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	const FVector& Location, int32 MaxCount) const
{
	return 0;
}

bool UNeonAIDeliverySpawner_General::IsGenerationDensityMet(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	const FVector& Location, float GenerationRadius) const
{
	return true;
}