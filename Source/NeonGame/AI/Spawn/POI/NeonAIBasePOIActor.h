#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerVolume.h"
#include "GameFramework/Actor.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "AI/Spawn/NeonAISpawnPoint.h"
#include "AI/Spawn/NeonAISpawnArea.h"
#include "AI/Spawn/NeonAISpawnTroop.h"
#include "NeonAIBasePOIActor.generated.h"

class UNeonAIPOIActorComponent;

UCLASS(BlueprintType, Abstract, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAIBasePOIActor : public AActor
{
	GENERATED_BODY()

private:
	// +++++ 非配置变量

#if WITH_EDITORONLY_DATA

	/** Normal editor sprite. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TObjectPtr<class UBillboardComponent> SceneViewSprite;

#endif // WITH_EDITORONLY_DATA

	// ----- 非配置变量

public:
	// +++++ 配置变量

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced, Category = "Spawn")
	//TObjectPtr<UNeonAISpawnEntryObject> EntryObject = CreateDefaultSubobject<UNeonAISpawnEntryObject>(TEXT("EntryObject"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	int32 ActorId = 0;

	// +++++ 配置变量
	
public:	
	// Sets default values for this actor's properties
	ANeonAIBasePOIActor();

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	bool IsActive() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	void SetActive(bool bActive);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	void SetPause(bool bPause);

	virtual void OnCallDealTrackableRequestSupport(UNeonAIPOIActorComponent* POIActorComponent) {};

public:
	template<template<typename...> typename TIt, template<typename...> typename TPtr, typename T>
	static void GetAllActorsOfClassWithTag(const UObject* WorldContextObject, FName Tag, TIt<TPtr<T>>& OutActors, bool bResetOuts = false, bool bPostLoad = false)
	{
		//static_assert(TIsDerivedFrom<T, INeonAISpawnableInterface>::IsDerived, "T must be extends INeonAISpawnableInterface!");
		QUICK_SCOPE_CYCLE_COUNTER(ANeonAIProcessPOIActor_GetAllActorsOfClass);
		if (bResetOuts)
		{
			OutActors.Reset();
		}

		UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);

		UClass* ActorClass = ::StaticClass<T>();
		// We do nothing if no is class provided, rather than giving ALL actors!
		if (ActorClass && World)
		{
			for (TActorIterator<T> It = bPostLoad ? TActorIterator<T>(World, ActorClass, EActorIteratorFlags::SkipPendingKill) : TActorIterator<T>(World, ActorClass); It; ++It)
			{
				T* Actor = *It;
				if (IsValid(Actor) && Actor->ActorHasTag(Tag))
				{
					OutActors.Add(Actor);
				}
			}
		}
	}

	template<template<typename...> typename TIt, template<typename...> typename TPtr, typename T>
	static void GetAllActorsOfClass(const UObject* WorldContextObject, TIt<TPtr<T>>& OutActors, bool bResetOuts = false, bool bPostLoad = false)
	{
		QUICK_SCOPE_CYCLE_COUNTER(ANeonAIProcessPOIActor_GetAllActorsOfClass);
		if (bResetOuts)
		{
			OutActors.Reset();
		}

		UClass* ActorClass = ::StaticClass<T>();
		// We do nothing if no is class provided, rather than giving ALL actors!
		if (ActorClass)
		{
			if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
			{
				for (TActorIterator<T> It = bPostLoad ? TActorIterator<T>(World, ActorClass, EActorIteratorFlags::SkipPendingKill) : TActorIterator<T>(World, ActorClass); It; ++It)
				{
					T* Actor = *It;
					OutActors.Add(Actor);
				}
			}
		}
	}

	template<template<typename...> typename TIt, template<typename...> typename TPtr, typename T>
	static void GetAllActorsWithInterfaceAndTag(const UObject* WorldContextObject, TSubclassOf<UInterface> Interface, FName Tag, TIt<TPtr<T>>& OutActors, bool bResetOuts = false, bool bPostLoad = false)
	{
		QUICK_SCOPE_CYCLE_COUNTER(ANeonAIProcessPOIActor_GetAllActorsWithInterface);
		if (bResetOuts)
		{
			OutActors.Reset();
		}


		// We do nothing if no interface provided, rather than giving ALL actors!
		if (!Interface)
		{
			return;
		}

		if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
		{
			for (FActorIterator It = bPostLoad ? FActorIterator(World, EActorIteratorFlags::SkipPendingKill) : FActorIterator(World); It; ++It)
			{
				T* Actor = Cast<T>(*It);
				if (IsValid(Actor) && Actor->GetClass()->ImplementsInterface(Interface) && Actor->ActorHasTag(Tag))
				{
					OutActors.Add(Actor);
				}
			}
		}
	}

	template<template<typename> class Container,
		template<typename...> class Wrapper,
		typename T>
	void ProcessNestedTemplate(Container<Wrapper<T>> items)
	{
	}

#if WITH_EDITOR

//public:
//	virtual void CheckAssets(bool IsPostLoad = false) {};
//
//	virtual void DrawReferenceActorsDebugLine() {};

#endif //WITH_EDITOR



#if WITH_EDITOR
public:
	template<template<typename> typename TIteratorType, typename TActorType/*, typename = TEnableIf<TIsDerivedFrom<TActorType, AActor>::Value>::Type*/>
	static void DrawReferenceSpawnableLines(const AActor* ByReferencedActor, const TIteratorType<TActorType>& ReferencedActors, FColor LineColor = FColor::White, bool bFixLineColor = true)
	{
		if (ByReferencedActor && !ReferencedActors.IsEmpty())
		{
			UWorld* World = ByReferencedActor->GetWorld();
			const FVector& StartLocation = ByReferencedActor->GetActorLocation();
			for (TActorType ReferencedActor : ReferencedActors)
			{
				auto GetReferencedActor = ReferencedActor.Get();
				if (GetReferencedActor)
				{
					const FVector& EndLocation = GetReferencedActor->GetActorLocation();

					if (bFixLineColor)
					{
						if (GetReferencedActor->GetClass()->IsChildOf(::StaticClass<class ANeonAISpawnPoint>()))
						{
							LineColor = FColor::Green;
						}
						else if (GetReferencedActor->GetClass()->IsChildOf(::StaticClass<class ANeonAISpawnArea>()))
						{
							LineColor = FColor::Blue;
						}
						else if (GetReferencedActor->GetClass()->IsChildOf(::StaticClass<class ANeonAISpawnTroop>()))
						{
							LineColor = FColor::Cyan;
						}
					}

					DrawDebugLine(
						World,
						StartLocation,
						EndLocation,
						LineColor,
						true, // Persistent lines
						-1,   // Duration
						0,    // Depth priority
						5.0f  // Thickness
					);
				}
			}
		}
	}

	template<template<typename> typename TIteratorType, typename TActorType>
	static void DrawReferenceSpawnPointLines(const AActor* ByReferencedActor, const TIteratorType<TActorType>& ReferencedActors)
	{
		DrawReferenceSpawnableLines<TIteratorType, TActorType>(ByReferencedActor, ReferencedActors, FColor::Green, false);
	}

	template<template<typename> typename TIteratorType, typename TActorType>
	static void DrawReferenceSpawnAreaLines(const AActor* ByReferencedActor, const TIteratorType<TActorType>& ReferencedActors)
	{
		DrawReferenceSpawnableLines<TIteratorType, TActorType>(ByReferencedActor, ReferencedActors, FColor::Blue, false);
	}

	template<template<typename> typename TIteratorType, typename TActorType>
	static void DrawReferenceSpawnTroopLines(const AActor* ByReferencedActor, const TIteratorType<TActorType>& ReferencedActors)
	{
		DrawReferenceSpawnableLines<TIteratorType, TActorType>(ByReferencedActor, ReferencedActors, FColor::Cyan, false);
	}

#endif //WITH_EDITOR
};

