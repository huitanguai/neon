#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Character.h"
#include "NeonAIMBBoss001Component.generated.h"

struct FLyraVerbMessage;
struct FGameplayTag;
class UWidget;
class ANeonAICharacter;
class UNeonAIHatredComponent;
class UNiagaraSystem;
class UHitReactionComponent;
class UNiagaraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPartStateChange, FName, PartName, bool, State);

USTRUCT(Blueprintable)
struct FTargetInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FVector FinalLocation;

	UPROPERTY(BlueprintReadWrite)
	FName SocketName;

	UPROPERTY(BlueprintReadWrite)
	bool LeftOrRight = true;
};

UENUM(BlueprintType)
enum class EMBBoss001Part : uint8
{
	//小眼球
	SmallEyes				UMETA(DisplayName = "小眼球"),
	//大眼球
	BigEyes				UMETA(DisplayName = "大眼球"),
	//喷管
	Nozzle				UMETA(DisplayName = "喷管"),
	//肺部
	Lungs				UMETA(DisplayName = "肺部"),
};

USTRUCT(Blueprintable)
struct FPartInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "部位名")
	FName PartName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "部位中心Socket，用来定位远程技能的起点")
	FName PartCenterSocket;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "部位类型")
	EMBBoss001Part PartType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "以怪物正前方为基础方向，顺时针起始角度, 比如StartYaw为300， EndYaw为60，表示当前部位视角范围为Boss正前方左右60度")
	float StartYaw = .0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "以怪物正前方为基础方向，顺时针结束角度, 比如StartYaw为300， EndYaw为60，表示当前部位视角范围为Boss正前方左右60度")
	float EndYaw = .0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "部位Socket对应材质的Mass参数名字")
	FName MaterialParameterName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "血条UI挂载的插槽, 配置了正确的插槽名字就会有血条 反之无")
	FName HpComponentSocketName;

};

UENUM(Blueprintable)
enum class EBoss001State : uint8
{
	//肺部正常
	LungsNormal,
	
	//肺部被破坏
	LungsBreak,
};

//部位破坏会修改行为树黑板对应的值
USTRUCT(Blueprintable)
struct FPartGroupParams
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "部位破坏组")
	TSet<FName> Parts;

	//记录每个部位被破坏的次数
	TMap<FName, int32> PartsBreakNum;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "以上配置的部位破坏时修改黑板的KeyName, 需要自行和行为树黑板那边对齐")
	FName KeyName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "触发一次全部破坏 增加BB的值")
	int32 IncreaseValue = 1;
	
};

UCLASS()
class UBoss001WidgetComponent : public UWidgetComponent
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintImplementableEvent)
	void SetPercent(float Percent);
	
};

//专属于 MBBoss001机制相关的组件
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable )
class UNeonAIMBBoss001Component  : public UActorComponent
{
	GENERATED_BODY()

public:

	UNeonAIMBBoss001Component();
	
	virtual void OnRegister() override;
	
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	//恢复所有小眼球和喷管
	UFUNCTION(BlueprintCallable)
	void RecoverAllEyesAndNozzle();
	
	//获取所有眼球的基本信息
	UFUNCTION(BlueprintCallable)
	TMap<FName, FPartInfo> GetAllEyesInfo();
	
	//获取所有部位状态
	UFUNCTION(BlueprintCallable)
	TMap<FName, bool> GetAllPartState();

	//获得部位的好坏
	UFUNCTION(BlueprintCallable)
	bool GetPartIsValid(FName PartName);
		
	//Boss眼球技能筛选目标
	UFUNCTION(BlueprintCallable)
	void LaserSkillFilterTarget();

	//筛选到目标的眼球 客户端会有表现
	UFUNCTION(NetMulticast, Reliable)
	void ActivateEyes(const TArray<FName>& Eyes);

	//激活或关闭眼球蓄力特效
	UFUNCTION(NetMulticast, Reliable)
	void ActivateChargeEffect(const TArray<FName>& Eyes, UNiagaraSystem* EffectAsset, bool OpenOrClose, bool IsHorizontal);

	UFUNCTION(BlueprintCallable)
	void ActivateChargeEffectByEvent(TSoftObjectPtr<UNiagaraSystem> Asset, bool OpenOrClose, bool IsHorizontal);
	
	UFUNCTION(BlueprintCallable)
	void StartOrEndRecordLocation(bool StartOrEnd);

	UFUNCTION(BlueprintCallable)
	TMap<FName, FTargetInfo> GetLockTargetInfo();

	UFUNCTION(BlueprintCallable)
	TMap<FName, FTargetInfo> GetLockTargetInfoByHorizontalLaser();
	
	UFUNCTION(BlueprintCallable)
	bool CheckInSight(AActor* TargetActor, FPartInfo PartInfo);	
	
	//部位被破坏
	UPROPERTY(BlueprintReadWrite)
	FPartStateChange PartStateChangeDelegate;
	
protected:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", DisplayName = "Boss每个部位的基础信息")
	TArray<FPartInfo> EyesInfo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", DisplayName = "Boss部位管理使用的材质插槽")
	FName MaterialSlotName;
	
#pragma region 小眼球配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "眼球筛选到目标的特效")
	TSoftObjectPtr<UNiagaraSystem> EyesActiveEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "眼球筛选到目标的特效的循环时间")
	float EyesActiveEffectTime = 3.0f;

	void DestroyEyesEffect();

	void DestroyChargeEffect();
	
	UPROPERTY()
	TArray<TObjectPtr<UNiagaraComponent>> EyesEffects;
	
	UPROPERTY()
	TArray<TObjectPtr<UNiagaraComponent>> ChargeEffects;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "眼球破坏的特效")
	TSoftObjectPtr<UNiagaraSystem> EyesBreakEffect;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "眼球恢复的特效")
	TSoftObjectPtr<UNiagaraSystem> EyesRecoverEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "小眼球眼球破坏时修改材质参数的值")
	float SmallEyesDestroyValue = .0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "小眼球眼球恢复时修改材质参数的值")
	float SmallEyesRecoverValue = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "肺部正常情况下 小眼球被破坏后恢复时间")
	float EyesRecoverTime = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|SmallEyes", DisplayName = "肺部被打破情况下 小眼球被破坏后恢复时间")
	float EyesRecoverTimeBreakDefense = 3.0f;
	
#pragma endregion

#pragma region 肺部配置
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Lungs", DisplayName = "肺部破坏的特效")
	TSoftObjectPtr<UNiagaraSystem> LungsBreakEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Lungs", DisplayName = "肺部破坏时修改材质参数的值")
	float LungsDestroyValue = .0f;

#pragma endregion

#pragma region 喷管配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Nozzle", DisplayName = "喷管破坏的特效")
	TSoftObjectPtr<UNiagaraSystem> NozzleBreakEffect;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Nozzle", DisplayName = "喷管恢复的特效")
	TSoftObjectPtr<UNiagaraSystem> NozzleRecoverEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Nozzle", DisplayName = "肺部正常情况下 喷管被破坏后恢复时间")
	float NozzleRecoverTime = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Nozzle", DisplayName = "肺部被打破情况下 喷管被破坏后恢复时间")
	float NozzleRecoverTimeBreakDefense = 3.0f;
#pragma endregion

#pragma region 部位破坏修改黑板值

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", DisplayName = "部位按组修改行为树黑板值")
	TArray<FPartGroupParams> PartGroupParams;
	
#pragma endregion
	
private:

#pragma region 部位客户端表现相关

	//初始化客户端Boss部位的表现
	void InitClientPartAppearance();

	//设置部位材质参数
	void SetPartMaterialParameter(FName ParameterName, float Value);
	
	//小眼球被破坏/恢复动态表现
	void OnSmallEyesStateChange(FName SocketName, FName MaterialParameterName, bool NewState);
	
	//肺部被破坏动态表现
	void OnLungsStateChange(FName SocketName, FName MaterialParameterName, bool NewState);
	
	//喷管被破坏/恢复动态表现
	void OnNozzleStateChange(FName SocketName, bool NewState);
	
#pragma endregion

#pragma region 部位血量显示

protected:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Health", DisplayName = "UI血量显示")
	TSubclassOf<UBoss001WidgetComponent> Boss001WidgetComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Health", DisplayName = "UI显示距离")
	float ShowDist = 3000.0f;
	
private:
	UBoss001WidgetComponent* GetOrCreateHealthWidgetComponent(FName SocketName);
	
	void InitPartHealthComponents();
	
	UPROPERTY()
	TMap<FName, TObjectPtr<UBoss001WidgetComponent>> PartHealthComponents;

	void SetShowPartHealth(bool NewShowPartHealth);
	
	UPROPERTY(Replicated)
	bool bShowPartHealth = false;

	FName BigEyesSocketName;

	UFUNCTION()
	void OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior, FGameplayTag NewBehavior);

	UFUNCTION()
	void OnPartHpChange(const FName& BodyPartName, float OldValue, float NewValue);

	UFUNCTION()
	void SetPartHp(FName SocketName, float Percent);

	void CheckHpComponentHide();

#pragma endregion
	
#pragma region 技能关联

	//眼球技能锁定目标的信息
	UPROPERTY()
	TMap<FName, FTargetInfo> LockTargets;

	TSet<FName> ActiveEyes;
	
	//实时记录锁定目标的位置（如果目标无效或者  脱离了攻击视角范围，即用最后一次的位置）
	bool RecordedLocation = false;
	
	UPROPERTY()
	TObjectPtr<ANeonAICharacter> OwnerCharacter = nullptr;
	
	UPROPERTY()
	TObjectPtr<UNeonAIHatredComponent> HateComponent = nullptr;

	UPROPERTY()
	TObjectPtr<UHitReactionComponent> HitReactionComponent = nullptr;

	//横向激光 每个眼睛 从左到右 从右到左 交替变换
	TMap<FName, bool> HorizontalLaserRecord;
	
#pragma endregion 技能关联

#pragma region Boss状态机制

	UPROPERTY(Replicated)
	EBoss001State BossState = EBoss001State::LungsNormal;

	void SetBossState(EBoss001State NewState);
	
	//所有部位的状态
	UPROPERTY(ReplicatedUsing = OnRep_AllPartState)
	TArray<bool> AllPartState;
	
	TArray<bool> ClientPartState;

	//眼球被破坏后恢复Timer
	TMap<FName, FTimerHandle> EyesRecoverTimerHandle;
	
	UFUNCTION()
	void OnRep_AllPartState();
	
	int32 FindIndexByPartName(FName PartName);

	FPartInfo FindPartInfo(FName PartName);

	//修改部位的状态
	void ChangePartState(FName PartName, bool State);

	//部位状态改变
	void OnPartStateChange(FName PartName, bool NewState);

	//给部位加血
	void RecoverPartHp(FName PartName);

	//检测组部位是否全部破坏
	void CheckPartGroup(FName PartName);
	
	//监听
	UFUNCTION()
	void OnOnPartStateChange(const FName& PartName, bool State);

	//脱战后的状态恢复
	UFUNCTION()
	void OnRecoveryStateFromCombat(FGameplayTag Channel, const FLyraVerbMessage& Payload);
	
#pragma endregion Boss状态机制
};
