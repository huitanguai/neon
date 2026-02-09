// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Task/LocationActorBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Messages/LyraVerbMessage.h"
#include "NeonInteractDeviceBase.generated.h"

class APawn;
class USphereComponent;
class UObject;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UInputAction;
class ULyraGameplayAbility;
class ALyraCharacter;
class ULyraAbilitySystemComponent;
class UInputMappingContext;
struct FFrame;
struct FHitResult;
struct FGameplayAbilitySpecHandle;
struct FAppliedInputContextData;
struct FInputActionInstance;

/* 任务交互设备基类，弃用ANeonInteractBase，保留部分看起来重复的代码是为了兼容老的交互设备 */
UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API ANeonInteractDeviceBase : public ALocationActorBase
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonInteractDeviceBase();

public:
	//可交互碰撞球
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<USphereComponent> InteractCollisionVolume;

	//交互UI组件
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UWidgetComponent> InteractWidget;

	//交互设备Mesh
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UStaticMeshComponent> InteractMesh;

	//设备UI
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UWidgetComponent> DeviceWidget;

	//相机ChildActor
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UChildActorComponent> ChildActor;

	//交互后，用来更改玩家位置的Box
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UStaticMeshComponent> LocationBox;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

#pragma region Interact
public:
	//重叠开始回调
	UFUNCTION(Category = "Neon|Interact")
	void OnInteractOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult);

	//重叠结束回调
	UFUNCTION(Category = "Neon|Interact")
	void OnInteractOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	//按键输入回调
	UFUNCTION(Category = "Neon|Interact")
	void OnInteractInput(ALyraCharacter* Interacter, int64 PUID);

	//显示交互图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void ShowInteractUI();

	//隐藏交互图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void HideInteractUI();

	//按键输入事件
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void OnInteractInputEvent(ALyraCharacter* Interacter, bool isBeginInteract);

	//能否交互
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	bool CanInteract(const ALyraCharacter* Interacter);

	//开始交互后组件回调
	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	void OnStartInteract(ALyraCharacter* Interacter);

	//结束交互后组件回调
	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	void OnEndInteract(ALyraCharacter* Interacter);

	// 开始交互
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Neon|Interact")
	void StartInteract();

	// 结束交互
	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	void EndInteract();

#pragma endregion

#pragma region Replicated
	UFUNCTION()
	void OnRep_Available();
#pragma endregion

#pragma region 弃用
	UFUNCTION(BlueprintCallable, Category = "Neon|Input")
	void RegisterPreProcessor();

	UFUNCTION(BlueprintCallable, Category = "Neon|Input")
	void UnregisterPreProcessor();
	/* 任意键输入 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Input")
	void OnAnyKeyPressedInputEvent(FKey Key);

	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Input")
	void OnAnyKeyReleasedInputEvent(FKey Key);

	//按键输入回调
	void HandAnyKeyPressed(FKey InKey);
	void HandAnyKeyReleased(FKey InKey);
	void HandKeyCancled();
#pragma endregion

#pragma region Input
	UFUNCTION(BlueprintCallable, Category = "Neon|Input")
	void RegisterInteractInput();
	UFUNCTION(BlueprintCallable, Category = "Neon|Input")
	void UnregisterInteractInput();

	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Input")
	void Input_InteractDevicePressed(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Input")
	void Input_InteractDeviceReleased(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);

#pragma endregion

#pragma region State
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Neon|InteractDevice")
	void ResetControl();

	UFUNCTION(BlueprintNativeEvent)
	void OnPlayerAttacked(ALyraCharacter* InCharacter);
#pragma endregion

#pragma region InteractionComponent
	/* 获取交互组件 */
	UFUNCTION(BlueprintCallable, Category = "Neon|InteractDevice")
	UNeonInteractionComponent* GetInteractionComponent(ALyraCharacter* InCharacter = nullptr);
#pragma endregion

#pragma region Message
public:
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Message", DisplayName = "ReceiveMessage")
	void ReceiveMessage(const FName& Message);

protected:
	UFUNCTION(BlueprintCallable, Category = "Neon|Message")
	void AddGameplayMessageLister(FGameplayTag Channel);

	UFUNCTION(BlueprintCallable, Category = "Neon|Message")
	void RemoveGameplayMessageLister();

	UFUNCTION(BlueprintCallable, Category = "Neon|Message")
	void OnHealthChangeEventMessage(FGameplayTag Channel, const FLyraVerbMessage& Message);
#pragma endregion

#pragma region Ability
	UFUNCTION(BlueprintCallable, Category = "Neon|Ability")
	void SendGameplayEvent(ALyraCharacter* InCharacter, FGameplayTag InTag, FGameplayEventData InPayload);
#pragma endregion

#pragma region Getter/Setter
public:
	FORCEINLINE bool IsAvailable() { return bAvailable; }
#pragma endregion

protected:
	/* 交互输入Action变量 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UInputAction> InteractInputAction;

	/* 设备监听的输入 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr<UInputMappingContext> InputMapping;

	/* 互动角色 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Neon|Interact")
	TObjectPtr <ALyraCharacter> InteractCharacter;

	/* 是否可用 */
	UPROPERTY(ReplicatedUsing = OnRep_Available)
	bool bAvailable{ true };

	FGameplayMessageListenerHandle HealthChangeEventHandle;

private:
	//输入绑定句柄
	TMap<int64, uint32> IABindHandles;

	float InteractEventGap = 0.7f;
	float CurTime;
};
