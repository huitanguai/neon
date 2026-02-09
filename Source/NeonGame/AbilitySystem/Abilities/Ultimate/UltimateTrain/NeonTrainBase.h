#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "NeonTrainBase.generated.h"


class ANeonTrainCarriageBase;
class AUltimateLaunchInstanceBase;
class UNeonUltimateTrainMoveComponent;
class UUltimateTrainCameraConfig;
class ALyraPlayerState;

class ALyraCharacter;
class USplineComponent;
class USceneComponent;
class UNeonUltimateLaunchPolicyBase;
class ANeonMissileCameraRig;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTrainCarriageReplicated, int64, PlayerUID, int32, UltimateSkillID);


UENUM(BlueprintType)
enum class ETrainDirection : uint8
{
	Clockwise		 UMETA(DisplayName="顺时针"),
	CounterClockwise UMETA(DisplayName="逆时针")
};


USTRUCT()
struct FTrainCarriageItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	int64 PlayerUID;
	
	UPROPERTY()
	int32 SkillID;
	
	FTrainCarriageItem(int64 PlayerUID = -1,int32 SkillID = -1)
		: PlayerUID(PlayerUID) , SkillID(SkillID)
	{
		
	}
	
	TSubclassOf<AActor> GetTrainCarriageActorClass() const;
	UUltimateTrainCameraConfig* GetOverrideCameraConfig() const;
	
};


USTRUCT()
struct FTrainCarriageArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FTrainCarriageItem> Items;

	UPROPERTY(NotReplicated)
	TMap<int32, TSubclassOf<AActor>> CarriageChildActorMap;

	// --- Delegates for external listeners ---
	// 这些委托本身不需要被同步，它们只是客户端上的事件信号
	UPROPERTY(NotReplicated)
	FOnTrainCarriageReplicated OnItemReplicated;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FTrainCarriageItem>(Items, DeltaParms, *this);
	}
	
	FTrainCarriageItem GetCarriageItem(int64 PlayerUID) const
	{
		for (auto FTrainCarriageItem = Items.CreateConstIterator(); FTrainCarriageItem; ++FTrainCarriageItem)
		{
			if (FTrainCarriageItem->PlayerUID == PlayerUID)
			{
				return *FTrainCarriageItem;
			}
		}
		return FTrainCarriageItem();
	}
	int32 GetSkillID(int64 PlayerUID) const
	{
		for (auto FTrainCarriageItem = Items.CreateConstIterator(); FTrainCarriageItem; ++FTrainCarriageItem)
		{
			if (FTrainCarriageItem->PlayerUID == PlayerUID)
			{
				return FTrainCarriageItem->SkillID;
			}
		}
		return -1;
	}
	
	//~FFastArraySerializer contract
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	//~End of FFastArraySerializer contract
};

template<>
struct TStructOpsTypeTraits<FTrainCarriageArray> : public TStructOpsTypeTraitsBase2<FTrainCarriageArray>
{
	enum { WithNetDeltaSerializer = true };
};



USTRUCT(BlueprintType)
struct FTrainLaunchPolicyItem
{
	friend FTrainLaunchPolicyContainer;
	GENERATED_BODY()
	
	FTrainLaunchPolicyItem(){};
	FTrainLaunchPolicyItem(UNeonUltimateLaunchPolicyBase* NewInstance){PolicyInstance = NewInstance;};
	FORCEINLINE bool operator== (const FTrainLaunchPolicyItem& Other) const
	{
		return Other.PolicyInstance == PolicyInstance;
	}
	UNeonUltimateLaunchPolicyBase* GetInstance()const {return PolicyInstance;}
	
protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNeonUltimateLaunchPolicyBase> PolicyInstance = nullptr;
};

USTRUCT(BlueprintType)
struct FTrainLaunchPolicyInstanceHandle
{
	GENERATED_BODY()
public:
	FORCEINLINE bool operator==(const FTrainLaunchPolicyInstanceHandle& Other) const
	{
		return Key == Other.Key;
	}
	
	
	FTrainLaunchPolicyInstanceHandle(){};
	FTrainLaunchPolicyInstanceHandle(uint8 InHashKey,ANeonTrainBase* InTrainBase)
	{
		Key = InHashKey;
		TrainBase = InTrainBase;
	}
	bool HandleIsValid()const;
	const FTrainLaunchPolicyItem* GetInstanceItem() const;
	ANeonTrainBase* GetTrainBase() const{return TrainBase.Get();};
	void SetTrainBase(ANeonTrainBase* InTrainBase){ TrainBase = InTrainBase;};
	uint8 GetKey() const{return Key;};
	
protected:
	UPROPERTY()
	uint8 Key = -1;
	UPROPERTY()
	TWeakObjectPtr<ANeonTrainBase> TrainBase;
};

USTRUCT(BlueprintType)
struct FTrainLaunchInstanceRegisterCache
{
	GENERATED_BODY()
public:
	FORCEINLINE bool operator==(const FTrainLaunchInstanceRegisterCache& Other) const
	{
		return PolicyInstanceHandle == Other.PolicyInstanceHandle && LaunchInstance == Other.LaunchInstance;
	}
	
	UPROPERTY()
	FTrainLaunchPolicyInstanceHandle PolicyInstanceHandle;
	UPROPERTY()
	TWeakObjectPtr<AUltimateLaunchInstanceBase> LaunchInstance;
};

USTRUCT(BlueprintType)
struct FTrainLaunchPolicyContainer
{
	GENERATED_BODY()
public:
	
	void Init(ANeonTrainBase* OwnerTrain){ OwnerTrainBase = OwnerTrain;}
	//Authority Only
	void CreateORGetIdlePolicyInstance(int64 PlayerID,int32 SkillID,TSubclassOf<UNeonUltimateLaunchPolicyBase> TemplatePolicyClass,UNeonUltimateLaunchPolicyBase*& OutNewInstancePtr);
	//All
	void RegisterPolicyInstance(UNeonUltimateLaunchPolicyBase* Instance);
	void RegisterLaunchInstance(FTrainLaunchPolicyInstanceHandle PolicyHandle,AUltimateLaunchInstanceBase* LaunchInstance);
	
	ANeonTrainBase* GetOwnerTrainBase() const;
	uint8 GetItemCurrentKey(const FTrainLaunchPolicyItem& ItemData) const;
	uint8 GetInstanceCurrentKey(const UNeonUltimateLaunchPolicyBase* PolicyInstance) const;
	const FTrainLaunchPolicyItem* FindItemByHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle);
	FTrainLaunchPolicyInstanceHandle GetHandleForPolicyInstance(const UNeonUltimateLaunchPolicyBase* LaunchInstance)const;
	
	void TickPolicy(float DeltaTime);
protected:
	UPROPERTY()
	TArray<FTrainLaunchPolicyItem> PolicyItems;
	UPROPERTY(NotReplicated)
	TWeakObjectPtr<ANeonTrainBase> OwnerTrainBase;
	
private:
	UPROPERTY()
	TArray<FTrainLaunchInstanceRegisterCache> WaitConfigCache;
	
	UPROPERTY()
	uint8 CurrentDynamicID = 0.;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUltimateLaunchPolicyRegister,const UNeonUltimateLaunchPolicyBase*,PolicyInstance);

UCLASS()
class NEONGAME_API ANeonTrainBase : public AActor
{
	GENERATED_BODY()

public:
	ANeonTrainBase();

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

	// 初始化车厢数组
	UFUNCTION()
	void InitializeCarriages();

	// 获取火车车厢位置
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FVector GetTrainCarLocation(int64 PlayerUID);
	
	// 获取车厢实例
	UFUNCTION(BlueprintCallable)
	ANeonTrainCarriageBase* GetTrainCarriageInst(int64 PlayerUID) const;

	// 获取车厢Index
	UFUNCTION(BlueprintCallable)
	int32 GetTrainCarriageIndex(int64 PlayerUID) const;
	

	UFUNCTION(BlueprintCallable)
	ANeonTrainCarriageBase* GetTrainHead() const;
	
	//获取车厢相机配置
	UFUNCTION(BlueprintPure)
	UUltimateTrainCameraConfig* GetTrainCarriageCameraConfig(int64 PlayerUID) const;

	// 切换车厢
	UFUNCTION()
	void SwitchTrainCarriage(int64 PlayerUID,int32 SkillID);

	// 更新车厢数组
	void UpdateTrainCarriageFastArray(int64 PlayerUID,int32 SkillID);

	UFUNCTION()
	void OnTrainCarriageReplicated(int64 PlayerUID, int32 UltimateSkillID);

	/** 更新炮台枪口位置 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UpdateMuzzleAngle(int64 PlayerUID, float Angle, FVector EndPoint);
	
	UFUNCTION(BlueprintCallable)
	void SetTrackSpline(USplineComponent* InSplineComp);
	
	UFUNCTION(BlueprintCallable,BlueprintAuthorityOnly,meta = (AutoCreateRefTerm = TargetPoint))
	FTrainLaunchPolicyInstanceHandle ConfirmLaunchActive(int64 PlayerID, const FDataRegistryId& DataID, const TArray<FVector>& TargetPoint);
	
	UFUNCTION(BlueprintPure)
	int32 GetUltimateSkillID(int64 PlayerID)const;
	
	const FTrainCarriageArray& GetCarriageArrayDataRef() const
	{
		return TrainCarriageArray;
	}
	
	
	FTrainLaunchPolicyContainer* GetTrainLaunchPolicyContainer()
	{
		return &TrainLaunchPolicyContainer;
	}

protected:
	UFUNCTION()
	void OnAnyPolicyStateChange(FGameplayTag ChannelTag,const FUltimateLaunchPolicyStateEventData& EventData);
	
	UFUNCTION()
	void HandleCameraRig(int64 InPlayerUID,FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle);
	
	
public:
	// 火车移动速度, cm/s
	UPROPERTY(EditAnywhere, Category = "Config|Movement")
	float TrackSpeed = 1000.0f;

	// 车厢间距
	UPROPERTY(EditAnywhere, Category = "Config|Movement")
	float CarriageSpacing = 500.0f;

	// 车厢长度, 0号索引为车头
	UPROPERTY(EditAnywhere, Category = "Config|Base")
	TArray<float> CarriagesLength;

	// 车厢指针, 0号索引为车头, 在各端单独赋值, 不复制
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UChildActorComponent>> Carriages;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|EmitEvent")
	TSubclassOf<ANeonTrainCarriageBase> TrainHeadClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|EmitEvent")
	TSubclassOf<ANeonTrainCarriageBase> TrainCarriageDefaultClass;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<ANeonTrainCarriageBase>> CarriagesInstance;
	
	
	// 技能发射事件Tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|EmitEvent")
	FGameplayTag EmitEventTag;

	/** 导弹发射事件Tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|LaunchEvent")
	FGameplayTag LaunchEventTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|EmitEvent")
	TSubclassOf<ANeonMissileCameraRig> CameraClass;

	UPROPERTY(BlueprintAssignable)
	FOnUltimateLaunchPolicyRegister OnUltimateLaunchPolicyRegister;
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TrainBase | Move")
	TObjectPtr<UNeonUltimateTrainMoveComponent> UltimateTrainMoveComponent;
	
	UPROPERTY(Replicated)
	FTrainCarriageArray TrainCarriageArray;
	
private:
	UPROPERTY(Transient)
	FTrainLaunchPolicyContainer TrainLaunchPolicyContainer;
	
	//For Local Clinet
	UPROPERTY(Transient)
	TObjectPtr<ANeonMissileCameraRig> CurrentCameraRig;
	UPROPERTY(Transient)
	TWeakObjectPtr<UNeonUltimateLaunchPolicyBase> CurrentFocusPolicy;
	UPROPERTY()
	bool IsInitCarriage = false;
};