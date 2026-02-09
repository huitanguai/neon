#pragma once

#include "MassRepresentationSubsystem.h"
#include "NeonMassAIRepresentationSubsystem.generated.h"

UCLASS()
class UNeonMassAIRepresentationSubsystem : public UMassRepresentationSubsystem
{
	GENERATED_BODY()

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;
	
public:
	// bool ForceReleaseEntityAgent(const FMassEntityHandle EntityHandle);
	//
	// void ForceRegisterEntityAgent(const FMassEntityHandle EntityHandle);
};
