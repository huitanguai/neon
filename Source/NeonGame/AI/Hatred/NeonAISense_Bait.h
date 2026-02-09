#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Perception/AISense.h"
#include "Perception/AISenseConfig.h"
#include "Perception/AISenseEvent.h"
#include "NeonAISense_Bait.generated.h"

class IAIPerceptionListenerInterface;

USTRUCT(BlueprintType)
struct FNeonAIBaitEvent
{
	GENERATED_USTRUCT_BODY()

	typedef class UNeonAISense_Bait FSenseClass;

	// 诱饵强度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	float Strength;

	// 诱饵范围，< 0代表无视距离限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	float Range;

	// 诱饵位置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	FVector Location;

	// 诱饵触发者
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	TObjectPtr<AActor> Instigator;

	// 诱饵标志
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	FGameplayTag Tag;

	// 指定诱饵的目标Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	TObjectPtr<AActor> SpecifyBaitedActor;

	// 是否是有效诱饵目标
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	uint8 bValidBait : 1;

	FNeonAIBaitEvent();

	FNeonAIBaitEvent(AActor* InInstigator, float InRange, float InPriority, const FVector& EventLocation, const FGameplayTag& EventTag = FGameplayTag::EmptyTag, bool bIsValidBait = true);

	FNeonAIBaitEvent(AActor* InInstigator, AActor* InSpecifyBaitTargetActor, float InPriority, const FVector& EventLocation, const FGameplayTag& EventTag = FGameplayTag::EmptyTag, bool bIsValidBait = true);
	
	void Compile();
	bool IsValid() const
	{
		return FAISystem::IsValidLocation(Location);
	}

	IAIPerceptionListenerInterface* GetBaitedActorAsPerceptionListener() const;
};

UCLASS()
class UNeonAISenseEvent_Bait : public UAISenseEvent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	FNeonAIBaitEvent Event;

	virtual FAISenseID GetSenseID() const override;

	FORCEINLINE FNeonAIBaitEvent GetBaitEvent()
	{
		Event.Compile();
		return Event;
	}
};

// 添加后BaitSense，结束时记得UnregisterSource
UCLASS()
class UNeonAISense_Bait : public UAISense
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FNeonAIBaitEvent> RegisteredBroadcastEvents;

	UPROPERTY()
	TArray<FNeonAIBaitEvent> RegisteredSingleTargetEvents;
public:
	UNeonAISense_Bait(const FObjectInitializer& ObjectInitializer);
	void RegisterEvent(const FNeonAIBaitEvent& Event);
	virtual void RegisterWrappedEvent(UAISenseEvent& PerceptionEvent) override;

	UFUNCTION(BlueprintCallable, Category = "NeonAI|Perception", meta = (WorldContext="WorldContextObject"))
	static void ReportBaitBroadcastEvent(UObject* WorldContextObject, AActor* Instigator, float Priority, float Range, FVector BaitLocation, FGameplayTag Tag, bool bIsValidBait = true);

	UFUNCTION(BlueprintCallable, Category = "NeonAI|Perception", meta = (WorldContext="WorldContextObject"))
	static void ReportSpecifyBaitEvent(UObject* WorldContextObject, AActor* Instigator, AActor* BaitedActor, float Priority, FVector BaitLocation, FGameplayTag Tag, bool bIsValidBait = true);
protected:
	virtual float Update() override;
};

UCLASS(meta = (DisplayName = "AI Bait sense config"), Config=Game)
class UNeonAISenseConfig_Bait : public UAISenseConfig
{
	GENERATED_BODY()

	UNeonAISenseConfig_Bait(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get())
		: Super(ObjectInitializer)
	{
		DebugColor = FColor::Purple;
		MaxAge = 10.f;
	}

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sense", NoClear, config)
	TSubclassOf<UNeonAISense_Bait> Implementation;

	virtual TSubclassOf<UAISense> GetSenseImplementation() const override;
};
