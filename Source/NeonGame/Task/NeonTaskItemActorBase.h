#pragma once

#include "CoreMinimal.h"
#include "LocationActorBase.h"
#include "TaskStateTreeType.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonTaskItemActorBase.generated.h"

UINTERFACE(NotBlueprintable)
class UNeonTaskItemActorInterface : public ULocationActorIdInterface
{
	GENERATED_BODY()
};

class NEONGAME_API INeonTaskItemActorInterface : public ILocationActorIdInterface
{
	GENERATED_IINTERFACE_BODY()

public:
	/** 获取此 Actor 的 Outer 的Level 的所属TaskLevelInstance 里的TaskActor 的GUID */
	virtual FGuid GetOuterLevelInstanceOwnerTaskActorGuid() const;

	/** 获取此 组件上的 对应的 物件状态 */
	virtual ETaskItemState GetTaskItemState() const;

	/** 获取外部生成器（如果被生成器生成，则为生成器ID，如果被大生成器选择，则为大生成器ID。） */
	virtual int32 GetOwnerSpawnerActorId() const;

	/** 设置外部生成器（如果被生成器生成，则为生成器ID，如果被大生成器选择，则为大生成器ID。） */
	virtual void SetOwnerSpawnerActorId(int32 NewID);

	/** 设置此 组件上的 对应的 物件状态 */
	virtual void SetTaskItemState(ETaskItemState NewState);

	/** 当 组件上的 物件状态 变更（客户端属性同步回调以及服务端调用Set时调用）*/
	virtual void OnStateChanged() = 0;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UNeonTaskItemActorComponent : public ULocationActorRegisterComponent
{
	GENERATED_BODY()

public:
	UNeonTaskItemActorComponent();

	// 在 BeginPlay 注册监听事件
	virtual void BeginPlay() override;

	// 在 EndPlay 自动注销监听
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable)
	FGuid GetOuterLevelInstanceOwnerTaskActorGuid() const;

	UFUNCTION(BlueprintCallable)
	ETaskItemState GetTaskItemState() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetTaskItemState(ETaskItemState NewState);

	UFUNCTION(BlueprintCallable)
	int32 GetOwnerSpawnerActorId() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetOwnerSpawnerActorId(int32 NewID);

protected:
	UFUNCTION()
	void ReceiveOnStateChanged(FGameplayTag InTag, const FTaskItemChangeStateMsgStruct& InMsg);

	UFUNCTION()
	void OnStateChanged();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

private:
	TArray<FGameplayMessageListenerHandle> HandleList;

	UPROPERTY(ReplicatedUsing = OnRep_TaskItemState)
	ETaskItemState TaskItemState;

	UFUNCTION()
	void OnRep_TaskItemState();

	// 外部生成器（如果被生成器生成，则为生成器ID，如果被大生成器选择，则为大生成器ID。）
	UPROPERTY(Replicated)
	int32 OwnerSpawnerActorId = INDEX_NONE;
};

UENUM(BlueprintType)
enum class EBuoyType : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Dis = 1 UMETA(DisplayName = "距离"),
	PickORSubmit = 2 UMETA(DisplayName = "拾取/提交"),
};

USTRUCT(BlueprintType)
struct NEONGAME_API FBuoyData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "浮标类型")
	EBuoyType Type = EBuoyType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText GetStr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText KeyStr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite,DisplayName = "浮标拾取/提交显示距离")
	float Dis = 2;
};

/*
 *	Neon任务物件Actor基类，任务系统要求物件都要IsChildOf（ANeonTaskItemActorBase）；
 *	监听事件需要对比事件发过来的GUID和GetOuterLevelInstanceOwnerTaskActorGuid是否一致；
 *	发送事件也需要带上GetOuterLevelInstanceOwnerTaskActorGuid获取的GUID；
 *	最重要的，涉及关键操作请服务端做，客户端同步，比如Spawn。
 */
UCLASS(BlueprintType)
class NEONGAME_API ANeonTaskItemActorBase : public AActor, public INeonTaskItemActorInterface
{
	GENERATED_BODY()

public:
	ANeonTaskItemActorBase();

	// ILocationActorIdInterface
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual int32 GetActorLocationId() const override;
	
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual int64 GetActorLocationInstanceId() const override;
	
	virtual void SetLocationId(int32 NewLocationId) override;
	
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual bool ResetLocationId(int32 NewLocationId) override;
	// ~ILocationActorIdInterface

	// INeonTaskItemActorInterface
	// 获取Outer中为ANeonTaskLevelInstance类型的LI，再拿到里面唯一的TaskActor的GUID。
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual FGuid GetOuterLevelInstanceOwnerTaskActorGuid() const override;
	
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual ETaskItemState GetTaskItemState() const override;
	
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual void SetTaskItemState(ETaskItemState NewState) override;
	
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual int32 GetOwnerSpawnerActorId() const override;
	
	UFUNCTION(BlueprintCallable, Category = "NeonTaskItemActorInterface")
	virtual void SetOwnerSpawnerActorId(int32 NewID) override;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "NeonTaskItemActorInterface")
	void OnStateChanged();
	// ~INeonTaskItemActorInterface

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	FBuoyData BuoyData;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="task")
	TObjectPtr<UNeonTaskItemActorComponent> NeonTaskItemActorComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 ActorId = 0;
};
