#pragma once

#include "IStateTreeSchemaProvider.h"
#include "NeonAIStateDefine.h"
#include "StateTreeExecutionTypes.h"
#include "StateTreeInstanceData.h"
#include "StateTreeReference.h"
#include "ActorPooling/NeonActorPoolInterface.h"
//#include "AI/Behavior/States/NeonAIBehaviorStateCommon.h"
#include "AI/Debug/NeonAIDebugInterface.h"
#include "Components/ControllerComponent.h"
#include "NeonAIStateManageComponent.generated.h"

struct FStateTreeExecutionContext;
struct FStateTreeEvent;
class ANeonAICharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAIBehaviorStateGroupChangedSignature, ENeonAIBehaviorStateGroup, NewState, ENeonAIBehaviorStateGroup, OldState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAIBehaviorStateChangedSignature, ENeonAIBehaviorState, NewState, ENeonAIBehaviorState, OldState);

DECLARE_MULTICAST_DELEGATE_TwoParams(FNeonAIBehaviorStateGroupChangedNativeSignature, ENeonAIBehaviorStateGroup /*NewState*/, ENeonAIBehaviorStateGroup /*OldState*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNeonAIBehaviorStateChangedNativeSignature, ENeonAIBehaviorState /*NewState*/, ENeonAIBehaviorState /*OldState*/);

UENUM()
enum class ENeonAIStateManageTreeType : uint8
{
	BehaviorTree = 0,
	Max
};

// TODO: 使用时改为Optional
// 用于描述一个运行时动态的重载行为状态
USTRUCT(BlueprintType)
struct FNeonAIBehaviorStateRuntimeOverrideInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAIBehaviorStateDescription BehaviorStateDesc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bOverride = false;
};

USTRUCT()
struct FNeonAIStateManageComponentExecutionExtension : public FStateTreeExecutionExtension
{
	GENERATED_BODY()

public:
	virtual void ScheduleNextTick(const FContextParameters& Context, const FNextTickArguments& Args) override;

	UPROPERTY()
	TObjectPtr<UNeonAIStateManageComponent> Component;
};

/**
 * AI状态管理组件
 */
UCLASS(Blueprintable, ClassGroup = NeonAI, HideCategories = (Activation, Collision), meta=(BlueprintSpawnableComponent))
class UNeonAIStateManageComponent : public UGameFrameworkComponent, public INeonObjectPoolInterface, public IStateTreeSchemaProvider, public INeonAIDebugInterface//, public IGameplayTaskOwnerInterface
{
	GENERATED_BODY()

public:
	UNeonAIStateManageComponent(const FObjectInitializer& ObjectInitializer);

	// 行为状态变更事件
	FDelegateHandle RegisterOnBehaviorStateGroupChanged(const FNeonAIBehaviorStateGroupChangedNativeSignature::FDelegate& Delegate);
	void UnregisterOnBehaviorStateGroupChanged(FDelegateHandle Handle);

	FDelegateHandle RegisterOnBehaviorStateChanged(const FNeonAIBehaviorStateChangedNativeSignature::FDelegate& Delegate);
	void UnregisterOnBehaviorStateChanged(FDelegateHandle Handle);

	UPROPERTY(BlueprintAssignable, Category = "Neon|AI|State")
	FNeonAIBehaviorStateGroupChangedSignature OnBehaviorStateGroupChanged;

	UPROPERTY(BlueprintAssignable, Category = "Neon|AI|State")
	FNeonAIBehaviorStateChangedSignature OnBehaviorStateChanged;

	// 读取接口
	UFUNCTION(BlueprintCallable)
	ENeonAIBehaviorStateGroup GetBehaviorStateGroup() const { return BehaviorStateGroup; }
	UFUNCTION(BlueprintCallable)
	ENeonAIBehaviorState GetBehaviorState() const { return BehaviorState; }
	UFUNCTION(BlueprintCallable)
	ENeonAILifeCycleState GetLifeCycleState() const { return LifeCycleState; }
	UFUNCTION(BlueprintCallable)
	ENeonAIAbnormalState GetAbnormalState() const { return AbnormalState; }
	UFUNCTION(BlueprintCallable)
	ENeonAIOutOfLogicControlState GetOutOfLogicControlState() const { return OutOfLogicControlState; }

	// 互斥状态切换接口
	UFUNCTION(BlueprintCallable)
	void SwitchToBehaviorStateGroup(ENeonAIBehaviorStateGroup NewGroup);
	UFUNCTION(BlueprintCallable)
	void SwitchToBehaviorState(ENeonAIBehaviorState NewState);
	UFUNCTION(BlueprintCallable)
	void SwitchToLifeCycleState(ENeonAILifeCycleState NewState);

	// 非互斥状态修改接口
	UFUNCTION(BlueprintCallable)
	bool IsInAbnormalState(ENeonAIAbnormalState StateMask, ENeonAIStateBitwiseOperation Operation) const;
	UFUNCTION(BlueprintCallable)
	void AddAbnormalState(ENeonAIAbnormalState StateMask);
	UFUNCTION(BlueprintCallable)
	void RemoveAbnormalState(ENeonAIAbnormalState StateMask);
	UFUNCTION(BlueprintCallable)
	void ClearAbnormalState();

	// 受击状态
	UFUNCTION(BlueprintCallable)
	void AddHitLevelState(ENeonAIAbnormalState StateMask);
	UFUNCTION(BlueprintCallable)
	void RemoveHitLevelState();
	UFUNCTION(BlueprintCallable)
	static ENeonAIAbnormalState GetAbnormalStateFromHitLevel(const FString& HitLevelStr);
	static const ENeonAIAbnormalState AllHitLevelStates;

	UFUNCTION(BlueprintCallable)
	bool IsInOutOfLogicControlState(ENeonAIOutOfLogicControlState State, ENeonAIStateBitwiseOperation Operation) const;
	UFUNCTION(BlueprintCallable)
	void AddOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask);
	UFUNCTION(BlueprintCallable)
	void RemoveOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask);
	UFUNCTION(BlueprintCallable)
	void ClearOutOfLogicControlState();

	// Debug 描述
	FString GetStateDebugString() const;

	ANeonAICharacter* GetAICharacter() const { return AICharacter.Get(); }

	virtual void DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

protected:
	virtual void BeginPlay() override;
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

	// INeonObjectPoolInterface begin
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	// INeonObjectPoolInterface end
	
	UFUNCTION(BlueprintCallable)
	void ResetStateCollection();
	
protected:
	UFUNCTION()
	void OnRep_BehaviorStateGroup(const ENeonAIBehaviorStateGroup OldBehaviorStateGroup);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_BehaviorStateGroup, meta = (AllowPrivateAccess = "true"))
	ENeonAIBehaviorStateGroup BehaviorStateGroup = ENeonAIBehaviorStateGroup::Relax;
	
	UFUNCTION()
	void OnRep_BehaviorState(const ENeonAIBehaviorState OldBehaviorState);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_BehaviorState, meta = (AllowPrivateAccess = "true"))
	ENeonAIBehaviorState BehaviorState = ENeonAIBehaviorState::Idle;
	
	UFUNCTION()
	void OnRep_LifeCycleState(const ENeonAILifeCycleState OldLifeCycleState);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_LifeCycleState, meta = (AllowPrivateAccess = "true"))
	ENeonAILifeCycleState LifeCycleState = ENeonAILifeCycleState::None;
	
	UFUNCTION()
	void OnRep_AbnormalState(const ENeonAIAbnormalState OldAbnormalState);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_AbnormalState, meta = (AllowPrivateAccess = "true"))
	ENeonAIAbnormalState AbnormalState = ENeonAIAbnormalState::None;
	
	UFUNCTION()
	void OnRep_OutOfLogicControlState(const ENeonAIOutOfLogicControlState OldOutOfLogicControlState);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_OutOfLogicControlState, meta = (AllowPrivateAccess = "true"))
	ENeonAIOutOfLogicControlState OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;

	// Native delegates for C++ listeners
	FNeonAIBehaviorStateGroupChangedNativeSignature BehaviorStateGroupChangedNative;
	FNeonAIBehaviorStateChangedNativeSignature BehaviorStateChangedNative;

	void BroadcastBehaviorStateGroupChanged(ENeonAIBehaviorStateGroup OldState, ENeonAIBehaviorStateGroup NewState);
	void BroadcastBehaviorStateChanged(ENeonAIBehaviorState OldState, ENeonAIBehaviorState NewState);

	UPROPERTY()
	TObjectPtr<ANeonAICharacter> AICharacter;

	// TODO: 异常状态栈实现
	// AbnormalStateStack

#pragma region Behavior State Detail

public:
	// 巡逻行为策略
	UFUNCTION(BlueprintCallable)
	ENeonAIPatrolBehaviorStrategy GetPatrolBehaviorStrategy() const { return PatrolBehaviorStrategy; }
	UFUNCTION(BlueprintCallable)
	void SetPatrolBehaviorStrategy(ENeonAIPatrolBehaviorStrategy NewStrategy);

	// 战斗行为策略
	UFUNCTION(BlueprintCallable)
	ENeonAICombatBehaviorStrategy GetCombatBehaviorStrategy() const { return CombatBehaviorStrategy; }
	UFUNCTION(BlueprintCallable)
	void SetCombatBehaviorStrategy(ENeonAICombatBehaviorStrategy NewStrategy);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAIPatrolBehaviorStrategy PatrolBehaviorStrategy;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAICombatBehaviorStrategy CombatBehaviorStrategy;

#pragma endregion

#pragma region StateTree

public:
	void ConditionalEnableStateTreeTick();

	virtual void ApplyBehaviorStateConfig(class UNeonAIBehaviorStateData* BehaviorStateConfig);

protected:
	//~ BEGIN IStateTreeSchemaProvider
	virtual TSubclassOf<UStateTreeSchema> GetSchema() const override;
	//~ END IStateTreeSchemaProvider

	virtual void ValidateStateTreeReference();

	virtual TValueOrError<void, FString> HasValidStateTreeReference() const;

	void EnableStateTreeTick();
	void DisableStateTreeTick();
	void ScheduleStateTreeTickFrame(const FStateTreeScheduledTick& NextTick);

	void InitializeAllStateTrees();
	void ResetAllStateTrees();
	void TickAllStateTrees(float DeltaTime);

protected:
	UPROPERTY(Transient)
	TArray<uint8> StateTreeEnableStatusArray;

#pragma endregion
	
// 行为状态树流转
#pragma region Behavior State
	
public:
	UFUNCTION(BlueprintCallable)
	void SetStartBehaviorStateTreeAutomatically(bool bStartAutomatically) { bStartBehaviorStateTreeAutomatically = bStartAutomatically; }
	
	void SetBehaviorStateTreeReference(FStateTreeReference NewBehaviorStateTreeReference);
	
	/** Sends event to the running StateTree. */
	UFUNCTION(BlueprintCallable)
	void SendBehaviorStateTreeEvent(const FStateTreeEvent& Event);

	/** Sends event to the running StateTree. */
	void SendBehaviorStateTreeEvent(const FGameplayTag Tag, const FConstStructView Payload = FConstStructView(), const FName Origin = FName());

	virtual bool SetBehaviorStateContextRequirements(FStateTreeExecutionContext& Context, bool bLogErrors = false);

	virtual bool CollectBehaviorStateExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> Descs, TArrayView<FStateTreeDataView> OutDataViews) const;
	
	void StartBehaviorStateTree();

	void PauseBehaviorStateTree(const FString& Reason);

	void ResumeBehaviorStateTree(const FString& Reason);

	void StopBehaviorStateTree();

	UFUNCTION(BlueprintCallable)
	void SetOverrideBehaviorStateInfo(const FNeonAIBehaviorStateRuntimeOverrideInfo& NewOverrideDesc);

	UFUNCTION(BlueprintCallable)
	FNeonAIBehaviorStateRuntimeOverrideInfo GetOverrideBehaviorStateInfo() const
	{
		return OverrideBehaviorStateInfo;
	}
	
protected:
	void ResetBehaviorStateTree();
	
	void TickBehaviorStateTree(const float DeltaTime);
	
	UPROPERTY(EditAnywhere, Category = BehaviorState, meta=(Schema="/Script/NeonGame.NeonAIStateManageSchema", SchemaCanBeOverriden))
	FStateTreeReference BehaviorStateTreeRef;

	UPROPERTY(EditAnywhere, Category = BehaviorState, meta=(Schema="/Script/NeonGame.NeonAIStateManageSchema"))
	FStateTreeReferenceOverrides LinkedBehaviorStateTreeOverrides;

	UPROPERTY(Transient)
	FStateTreeInstanceData BehaviorStateInstanceData;

private:
	UPROPERTY(Transient)
	FNeonAIBehaviorStateRuntimeOverrideInfo OverrideBehaviorStateInfo;
	
	UPROPERTY(EditAnywhere, Category = BehaviorState)
	uint8 bStartBehaviorStateTreeAutomatically : 1 = false;
	
	uint8 bIsRunningBehaviorStateTree : 1 = false;

	uint8 bIsPausedBehaviorStateTree : 1 = false;
	
#pragma endregion

public:
	FString GetDebugName() const;
};
