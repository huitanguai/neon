
#pragma once

#include "Components/PawnComponent.h"
#include "Delegates/DelegateCombinations.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "NeonAbilityNetworkHelperComponent.generated.h"


// 技能网络事件负载
USTRUCT(BlueprintType)
struct FNeonAbilityNetEventPayload
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FHitResult HitResult;

	UPROPERTY()
	FTransform Transform;

	FNeonAbilityNetEventPayload()
	{
	}

	FNeonAbilityNetEventPayload(const FHitResult& InHitResult)
	{
		HitResult = InHitResult;
	}

	FNeonAbilityNetEventPayload(const FTransform& InTransform)
	{
		Transform = InTransform;
	}
};

// 技能网络事件
USTRUCT(BlueprintType)
struct FNeonAbilityNetEvent
{
	GENERATED_BODY()

	/** 事件标签 */
	UPROPERTY(BlueprintReadWrite)
	FGameplayTag EventTag;

	UPROPERTY(BlueprintReadWrite)
	FNeonAbilityNetEventPayload Payload;
};

// 动态多播委托
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilityNetEventDelegate, const FNeonAbilityNetEvent&, Event);


UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NEONGAME_API UNeonAbilityNetworkHelperComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	UNeonAbilityNetworkHelperComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// Returns the UNeonAbilityNetworkHelperComponent if one exists on the specified actor.
	UFUNCTION(BlueprintPure)
	static UNeonAbilityNetworkHelperComponent* FindNetworkHelperComponent(const AActor* Actor) 
	{ 
		return (Actor ? Actor->FindComponentByClass<UNeonAbilityNetworkHelperComponent>() : nullptr); 
	}

	/** 从客户端发送数据到DS */
	UFUNCTION(BlueprintCallable)
	void SendEventToServer(FGameplayTag EventTag, const FNeonAbilityNetEventPayload& EventPayload);

	/** 在权威端广播事件到一个客户端 */
	UFUNCTION(BlueprintCallable)
	void SendEventToClient(FGameplayTag EventTag, const FNeonAbilityNetEventPayload& EventPayload);

	// 事件监听接口, 通过事件名进行注册  
	UFUNCTION()
	FOnAbilityNetEventDelegate& RegisterEventCallback(FGameplayTag EventTag);

	// 事件解注册
	UFUNCTION()
	bool UnregisterEventCallback(FGameplayTag EventTag);

protected:
	UFUNCTION(Server, Reliable)
	void ServerHandleEvent(const FNeonAbilityNetEvent& Event);

	UFUNCTION(Client, Reliable)
	void ClientHandleEvent(const FNeonAbilityNetEvent& Event);

private:
	// 事件监听器 key=EventTag
	TMap<FGameplayTag, FOnAbilityNetEventDelegate> EventListeners;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};