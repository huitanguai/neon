#include "NeonAIHatredTargetFilter.h"

#include "NeonAIHatredCommon.h"

bool UNeonAIHatredTargetFilterBase::IsActorPassFilter_Implementation(
	const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	// 无效Filter直接Pass
	if (!IsValidFilter())
	{
		return true;
	}
	return IsActorPassFilterInner(CandidateInfo);
}

void UNeonAIHatredTargetFilterBase::Tick_Implementation(const float DeltaTime)
{
	TickInner(DeltaTime);
}

bool UNeonAIHatredTargetFilterBase::IsValidFilter_Implementation() const
{
	return ValidTime == -1.f || Age <= ValidTime;
}

void UNeonAIHatredTargetFilterBase::TickInner(const float DeltaTime)
{
	Age += DeltaTime;
}

bool UNeonAIHatredTargetFilterBase::IsActorPassFilterInner(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	return true;
}

bool UNeonAIHatredTargetFilter_BlockAll::IsActorPassFilterInner(
	const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	return false;
}

bool UNeonAIHatredTargetFilter_SpecifyActor::IsValidFilter_Implementation() const
{
	return SpecifyActor.IsValid() && Super::IsValidFilter_Implementation();
}

bool UNeonAIHatredTargetFilter_SpecifyActor::IsActorPassFilterInner(
	const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	if (SpecifyActor != nullptr && SpecifyActor.Get() == CandidateInfo.CandidateActor)
	{
		return false;
	}
	return true;
}

bool UNeonAIHatredTargetFilter_SpecifyClass::IsValidFilter_Implementation() const
{
	return IsValid(SpecifyClass) && Super::IsValidFilter_Implementation();
}

bool UNeonAIHatredTargetFilter_SpecifyClass::IsActorPassFilterInner(
	const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	if (SpecifyClass != nullptr && CandidateInfo.CandidateActor.IsValid() && CandidateInfo.CandidateActor->GetClass()->IsChildOf(SpecifyClass))
	{
		return false;
	}
	return true;
}
