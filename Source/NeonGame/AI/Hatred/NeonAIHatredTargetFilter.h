#pragma once
#include "Templates/SubclassOf.h"

#include "NeonAIHatredTargetFilter.generated.h"

struct FNeonAIHatredTargetCandidateInfo;

UCLASS(Abstract, BlueprintType, EditInlineNew, DefaultToInstanced)
class UNeonAIHatredTargetFilterBase : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool IsActorPassFilter(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void Tick(const float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool IsValidFilter() const;
	
	virtual void TickInner(const float DeltaTime);
	
	UFUNCTION(BlueprintCallable)
	void SetValidTime(float NewValidTime) { ValidTime = NewValidTime; }
	
	UFUNCTION(BlueprintCallable)
	double GetAge() const { return Age; }
	
protected:
	virtual bool IsActorPassFilterInner(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const;
	
	// 有效时间配置，-1表示永久有效
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ValidTime = -1.f;
	
	// 年龄，单位秒
	double Age = 0.f;
};

UCLASS()
class UNeonAIHatredTargetFilter_BlockAll : public UNeonAIHatredTargetFilterBase
{
	GENERATED_BODY()

protected:
	virtual bool IsActorPassFilterInner(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const override;
};

UCLASS()
class UNeonAIHatredTargetFilter_SpecifyActor : public UNeonAIHatredTargetFilterBase
{
	GENERATED_BODY()

public:
	virtual bool IsValidFilter_Implementation() const override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<AActor> SpecifyActor;
	
protected:
	virtual bool IsActorPassFilterInner(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const override;
};

UCLASS()
class UNeonAIHatredTargetFilter_SpecifyClass : public UNeonAIHatredTargetFilterBase
{
	GENERATED_BODY()

public:
	virtual bool IsValidFilter_Implementation() const override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> SpecifyClass;
	
protected:
	virtual bool IsActorPassFilterInner(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const override;
};
