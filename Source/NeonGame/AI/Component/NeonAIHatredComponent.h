#pragma once

// 仇恨组件，尽量只做感知和仇恨相关的计算

#include "CoreMinimal.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "Components/ActorComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AIPerceptionComponent.h"
#include "AI/NeonAICommon.h" 
#include "AI/Hatred/NeonAIHatredBucket.h"
#include "AI/Hatred/NeonAIHatredCommon.h"
#include "AI/Hatred/NeonAIHatredTargetFilter.h"
#include "NeonAIHatredComponent.generated.h"

// 前向声明GameplayDebugger类别作为友元类
class UGameplayDebuggerCategory_NeonAIHatred;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAIHatredPerceivedDynamicDelegate, const FGameplayTag, EventTag, const FNeonAIHatredPerceivedEventData&, EventData);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNeonAIHatredPerceivedDelegate, const FGameplayTag, const FNeonAIHatredPerceivedEventData&);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAIHatredTargetChangeDelegate, const FNeonAIHatredTargetRuntimeData&, OldTarget, const FNeonAIHatredTargetRuntimeData&, NewTarget);

class UAIPerceptionComponent;
class ANeonAIController;

USTRUCT(Blueprintable)
struct NEONGAME_API FNeonAITargetBroadcastInfo
{
	GENERATED_BODY()

	FNeonAITargetBroadcastInfo()
	{
		LastNotifyIntervalTime = -1.f;
		LastNotifyLocation = FVector::ZeroVector;
	}

	FNeonAITargetBroadcastInfo(float InLastNotifyIntervalTime, FVector InLastNotifyLocation)
	{
		LastNotifyIntervalTime = InLastNotifyIntervalTime;
		LastNotifyLocation = InLastNotifyLocation;
	}

	// 上一次通知后间隔了多长时间
	UPROPERTY(BlueprintReadOnly)
	float LastNotifyIntervalTime = -1.f;

	// 通知时目标的位置
	UPROPERTY(BlueprintReadOnly)
	FVector LastNotifyLocation = FVector::ZeroVector;
};

// AI的目标信息
USTRUCT(Blueprintable)
struct NEONGAME_API FNeonAIHatredTargetInfo
{
	GENERATED_BODY()

	// 感知到目标的时候它的位置
	UPROPERTY(BlueprintReadOnly)
	FVector PerceivedTargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	ENeonAIEnemyTargetType EnemyTargetType = ENeonAIEnemyTargetType::Default;

	// 是否是重点关注目标，默认为false
	//UPROPERTY(BlueprintReadOnly)
	//bool IsImportantAttentionObject = false;

	// 全局特殊仇恨对象，为当前AI设置的特殊关注对象 会获得额外的评分
	//UPROPERTY(BlueprintReadOnly)
	//float ImportantAttentionObjectScore = 0.f;

	// 感知优先级得分
	//UPROPERTY(BlueprintReadOnly)
	//float PerceptLevelScore = 0.f;

	// 距离优先级得分
	//UPROPERTY(BlueprintReadOnly)
	//float DistanceScore = 0.0f;

	// 该对象对当前AI造成的伤害威胁评分
	//UPROPERTY(BlueprintReadOnly)
	//float TargetThreatScore = 0.0f;

	// 目标能够被追踪的剩余Token数目，所占的百分比；剩余Token越少，这项的得分越低
	//UPROPERTY(BlueprintReadOnly)
	//float TargetTraceTokenScore = 0.f;

	// 目标血量得分，血量越低，得分越高
	//UPROPERTY(BlueprintReadOnly)
	//float TargetHealthScore = 0.f;

	// 最终的总得分
	//UPROPERTY(BlueprintReadOnly)
	//float FinalTotalScore = 0.f;
	
	// [策划需求] 对于识别到的对象，出视野一段时间后，从识别到->感知到
	UPROPERTY(BlueprintReadOnly)
	float OutSightSenseTimeCount = -1;

	// <0对应还未被视觉感知到，视觉感知累积时间，如果中间出了视野范围，则需要重置
	UPROPERTY(BlueprintReadOnly)
	float EnterSightSenseTimeCount = -1; 

	// false 对应感知到，true对应识别到 [策划需求是连续视觉中出现X秒才算识别到]
	UPROPERTY(BlueprintReadOnly)
	ENeonAIEnemyDetectionMode EnemyDetectionMode = ENeonAIEnemyDetectionMode::None;

	// 目标延迟保留时间，<=0后会被清理，感知到-->遗忘的衰减时间
	UPROPERTY(BlueprintReadOnly)
	float TargetDecayTime = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FNeonAITargetBroadcastInfo BroadcastInfo;
};

USTRUCT(Blueprintable)
struct NEONGAME_API FNeonAISightTargetInfo
{
	GENERATED_BODY()

	FNeonAISightTargetInfo()
	{
		EnterSightSenseTimeCount = 0;
	}

	FNeonAISightTargetInfo(const FAIStimulus& InAIStimulus)
	{
		EnterSightSenseTimeCount = 0;
		AIStimulus = InAIStimulus;
	}

	FNeonAISightTargetInfo(float InEnterSightSenseTimeCount, const FAIStimulus& InAIStimulus)
	{
		EnterSightSenseTimeCount = InEnterSightSenseTimeCount;
		AIStimulus = InAIStimulus;
	}

	UPROPERTY(BlueprintReadOnly)
	float EnterSightSenseTimeCount = 0;

	UPROPERTY(BlueprintReadOnly) 
	FAIStimulus AIStimulus;
};

USTRUCT(Blueprintable)
struct NEONGAME_API FNeonAIDamageTargetInfo
{
	GENERATED_BODY()

	FNeonAIDamageTargetInfo() : AccumDamage(0.f)
	{
	}

	FNeonAIDamageTargetInfo(const FAIStimulus& InAIStimulus, float InAccumDamage) : AIStimulus(InAIStimulus), AccumDamage(InAccumDamage)
	{
	}
	
	UPROPERTY(BlueprintReadOnly) 
	FAIStimulus AIStimulus;
	
	// 累计伤害
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float AccumDamage;

	// 清楚累计伤害的定时器
	FTimerHandle ClearAccumDamage_TimerHandle;	
};

USTRUCT(Blueprintable)
struct NEONGAME_API FNeonAIResultTargetInfo
{// 仇恨系统选择的目标信息，包含主目标和普通目标
	GENERATED_BODY()

	FNeonAIResultTargetInfo()
	{
		EnemyTargetType = ENeonAIEnemyTargetType::Default;
		TargetActor = nullptr;
		EnemyDetectionMode = ENeonAIEnemyDetectionMode::None;
		TargetLocation = FAISystem::InvalidLocation;
	}

	FNeonAIResultTargetInfo(ENeonAIEnemyTargetType InEnemyTargetType, ENeonAIEnemyDetectionMode InEnemyDetectionMode, AActor* InTargetActor, const FVector& InTargetLocation)
	{
		EnemyTargetType = InEnemyTargetType;
		EnemyDetectionMode = InEnemyDetectionMode;
		TargetActor = InTargetActor;
		TargetLocation = InTargetLocation;
	}

	UPROPERTY(BlueprintReadOnly)
	ENeonAIEnemyTargetType EnemyTargetType = ENeonAIEnemyTargetType::Default;

	UPROPERTY(BlueprintReadOnly)
	ENeonAIEnemyDetectionMode EnemyDetectionMode = ENeonAIEnemyDetectionMode::None;

	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FVector TargetLocation;
};

// AI的感知组件
UCLASS(ClassGroup=AI, HideCategories=(Activation, Collision), meta=(BlueprintSpawnableComponent), config=NeonAI)
class NEONGAME_API UNeonAIHatredComponent : public UActorComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

	// 声明GameplayDebugger类别为友元类，允许它访问私有成员
	friend class UGameplayDebuggerCategory_NeonAIHatred;

public:	
	// Sets default values for this component's properties
	UNeonAIHatredComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	void CleanUp();
	// TODO: 怪物死亡时，立即清空仇恨信息
	
public:
    // 获取仇恨列表里面仇恨值最高的玩家
	UFUNCTION(BlueprintCallable, Category = "Hatred")
	FNeonAIResultTargetInfo GetHighestHatredScoreTarget() const;

	// 强制添加未在仇恨列表中的物体进入仇恨候选列表
	UFUNCTION(BlueprintCallable, Category = "Hatred")
	bool ForceAddPotentialTarget(AActor* TargetActor, bool bEnableBroadcast = false);
	
	// 添加队伍传播目标
	void AddBroadcastTarget(AActor* TargetActor);

	// 普通初步筛选的普通目标和特殊目标
	TArray<FNeonAIResultTargetInfo> GetPriorityHatredScoreTarget() const;

	// 添加敌人类型和索敌范围，便于针对不同类型对象，进行不同范围的索敌
	void RegisterEnemyTypeAndDetectionRange(ENeonAIEnemyTargetType EnemyType, float TargetSelectDistance);
	
	// 是否在仇恨列表中
	bool IsInPotentialTargets(const AActor* TargetActor);

	// 对象是否已经识别到
	bool IsTargetRecognized(const AActor* TargetActor);
protected:
	// 初始化LocalPawn
	void InitLocalPawn();
	// 感知器注册
	void PerceptedEventRegister();
	// 感知对象更新
	UFUNCTION()
	void OnPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo);
	void OnClearAccumDamage(TWeakObjectPtr<AActor> InTarget);
	// 是否是有效的目标对象
	bool ValidActorCheck(AActor* TargetActor);
	// 收集潜在目标
	void GatherPotentialTargets(float DeltaTime);
	// 清理过期的仇恨目标（目标死亡、玩家超出仇恨时长等）,更新相关感知时间累积等
	void PotentialTargetStateUpdate(float DeltaTime);
	// 是否是被关注的类型
	bool IsInWatchList(const AActor* TargetActor);
	// 处理视觉目标
	void ProcessSightTargets(TMap<TObjectPtr<AActor>, FNeonAISightTargetInfo>& CachePerceptedActors, float DeltaTime);
	// 处理感知到的目标
	void ProcessPerceptedTargets(TMap<TObjectPtr<AActor>, FNeonAIDamageTargetInfo>& CachePerceptedActors, float DeltaTime, ENeonAISenseType AISenseType);
	// 处理传播的目标
	void ProcessBroadcastTargets(float DeltaTime);
	// 清理目标
	void ClearTargetRecords(float DeltaTime);
	// 每隔一段时间广播一次仇恨目标
	void BroadcastTargetsOnTime(float DeltaTime);
	// 广播当前目标
	void BroadcastCurrentTarget(AActor* TargetActor);
	// 目标进入候选列表
	void AddPotentialTarget(AActor* TargetActor, ENeonAISenseType AISenseType, bool bEnableBroadcast = true);
	// Debug
	void DebugHaredTarget(float DeltaTime);
protected:
	// 仇恨目标选择时的默认距离范围限制(索敌范围 cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Target", meta = (ClampMin = 500, UIMin = 500))
	float TargetSelectDistanceLimit = 5000.f;

	// 从感知到完全丢失目标的最大追踪时间(s)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Target", meta = (ClampMin = 5, ClampMax = 120, UIMin = 5, UIMax = 120))
	float MaxTrackTimeOfTarget = 60.0f;

	// 识别到目标时传播给多大范围内的队友(cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Broadcast", meta = (ClampMax = 20000, UIMax = 20000))
	float TargetBroadcastDistance = 2000.0f;

	// 每隔多长时间传播一次识别到的目标(cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Broadcast", meta = (ClampMax = 20000, UIMax = 20000))
	float TargetBroadcastTimeInterval = 0.5f;

	// 对于传播过来的目标信息，接收者只考虑多少范围以内的目标(cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Broadcast", meta = (ClampMax = 20000, UIMax = 20000))
	float BroadcastTargetAcceptDistance = 5000.0f;

	// 需要关注的类型列表，一般主要关注玩家
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Hatred|Target")
	TArray<TSubclassOf<AActor>> FilterWatchList;

	// 单独的视觉检测多长时间后进入到感知到
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Hatred|Perceive", meta = (ClampMin = 0, UIMin = 0))
	float SightCountTimeDetectedToPerceive = 1.0f;

	// 感知到的目标，持续视觉检测多长时间后进入到识别到
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Hatred|Perceive", meta = (ClampMin = 0, UIMin = 0))
	float SightCountTimePerceiveToRecognize = 1.0f;

	// 识别到的目标，离开视觉检测多长时间后进入到感知到
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Hatred|Perceive", meta = (ClampMin = 0, UIMin = 0))
	float SightCountTimeRecognizeToPerceive = 1.0f;

protected:
	// Config Begin
	// 对于一些变量如果希望在打包后的DS里面继续修改，可以将相关变量加上config，注意避免和蓝图可修改变量冲突
	// 对应的配置文件DefaultNeonAI.ini, exp: [/Script/NeonGame.NeonAIHatredComponent]
	// 小于0则表示未添加对应配置值

	// 配置重载：通缉AI的目标消失后的最大追踪时间(s)
	UPROPERTY(config, VisibleAnywhere, Category = "Hatred|Config")
	float ConfigMaxTrackTimeOfTarget = -1;

	// 配置重载：最大索敌范围(cm) for 通缉AI
	UPROPERTY(config, VisibleAnywhere, Category = "Hatred|Config")
	float ConfigTargetSelectDistanceLimit = -1;

	// 配置重载：是否在大小地图上显示图标
	UPROPERTY(config, VisibleAnywhere, Category = "Hatred|Config")
	float ConfigTargetBroadcastDistance = -1;

	// 配置变量修改对应变量
	void ConfigVariableOverload();
	// Config End
private:
	// 缓存感知组件
	UPROPERTY(Transient)
	TObjectPtr<UAIPerceptionComponent> RecordPerceptionComp = nullptr;

	// 缓存Pawn对象
	UPROPERTY(Transient)
	TObjectPtr<AActor> LocalPawn = nullptr;

	// 缓存AIController
	UPROPERTY(Transient)
	TObjectPtr<ANeonAIController> NeonAIController = nullptr;

	// 视觉通道感知对象
	UPROPERTY(Transient)
	TMap<TObjectPtr<AActor>, FNeonAISightTargetInfo> CachePerceptedSightActors;

	// 伤害通道感知对象
	UPROPERTY(Transient)
	TMap<TObjectPtr<AActor>, FNeonAIDamageTargetInfo> CachePerceptedDamageActors;

	// 队友通知通道对象
	UPROPERTY(Transient)
	TMap<TObjectPtr<AActor>, FNeonAITargetBroadcastInfo> CacheBroadcastActors;

	// 仇恨候选者列表
	UPROPERTY(Transient)
	TMap<TObjectPtr<AActor>, FNeonAIHatredTargetInfo> PotentialTargets;

	// 存储敌人类型和索敌范围映射表，为了应对不同类型敌人索敌范围不一致的情况
	UPROPERTY(Transient)
	TMap<ENeonAIEnemyTargetType, float> EnemyTypeToDetectionDisSqrMap;

	float DefaultTargetSelectDisSqr = 25000000.0f;

#pragma region ["Hatred|Bucket"]
	
public:
	void SetHatredBucketConfig(UNeonAIHatredConfig* InHatredConfig);

	// 发送仇恨感知广播事件
	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket", meta = (WorldContext="WorldContextObject", AdvancedDisplay="Strength"))
	void ReportHatredBroadcastEvent(UObject* WorldContextObject, AActor* TargetActor, FVector LastKnowLocation, float BroadcastRange, float InformationAge, float Strength) const;

	// 获取当前所有被识别到的Actor
	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket")
	TArray<AActor*> GetAllIdentifiedActors() const;

	// 判断一个Actor是否被识别到
	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket")
	bool IsActorIdentified(const AActor* TargetActor) const;

	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket", meta=(AutoCreateRefTerm="HatredTag"))
	bool IsActorValidHatredTarget(const AActor* TargetActor, const ENeonAIEnemyDetectionMode ValidMode, const FGameplayTag& HatredTag) const;

	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket")
	bool IsHatredTagHasValidTarget(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode ValidMode) const;

	UFUNCTION(BlueprintCallable, Category = "Hatred|Bucket")
	TArray<AActor*> GetTargetActorsByHatredTag(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode ValidMode) const;

	// 获取仇恨标签对应桶类型
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	ENeonAIHatredBucketType GetHatredBucketType(const FGameplayTag& HatredTag) const;

	// 获取仇恨标签对应的仇恨配置
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	const UNeonAIHatredCalculateInfo* GetHatredCalculateInfo(const FGameplayTag& HatredTag) const;

	// 获取最高仇恨目标信息
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	const FNeonAIHatredTargetRuntimeData& GetHighestHatredTargetRuntimeData() const;

	// 获取完整仇恨配置
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	const UNeonAIHatredConfig* TryGetHatredConfig() const;

	// 仇恨桶机制是否失效
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	bool IsHatredBucketValid() const;

	// 获取对应控制角色
	AActor* GetLocalPawn() const { return LocalPawn; };

	// 获取对应目标相关感知信息
	const FAIStimulus* GetTargetSenseStimulus(AActor* TargetActor, const FAISenseID& SenseID) const;

	// 获取目标伤害目标信息
	const FNeonAIDamageTargetInfo* GetDamageTargetInfo(const AActor* TargetActor) const;
	
	// 仇恨标签对象是否有有效感知刺激信息
	bool WasHatredTagTargetAnyStimulusSuccessfullySensed(const FGameplayTag& HatredTag, const AActor* TargetActor) const;

	// 获取感知通道最高仇恨分数
	float GetTargetHighestHatredScoreWithSenseID(const AActor* TargetActor, const FAISenseID& SenseID, bool bCheckOverPerceived = false, bool bCheckOverIdentify = false, bool bReturnFirstValid = true) const;

	// 获取目标最高仇恨分数
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	float GetTargetHighestHatredScore(const AActor* TargetActor, bool bCheckOverPerceived = false, bool bCheckOverIdentify = false, bool bReturnFirstValid = true) const;

	// TODO: 改为从委托触发
	// 处理仇恨标签下仇恨实例感知事件
	void OnReceivedHatredBucketPerceivedEvent(const FGameplayTag& EventTag, const FNeonAIHatredPerceivedEventData& HatredEventData) const;

	// TODO: 改为从委托触发
	// 处理仇恨标签下仇恨广播分数到达感知事件
	void OnReceivedHatredBucketBroadcastScorePerceivedEvent(const FGameplayTag& EventTag, const FNeonAIHatredPerceivedEventData& BroadcastEventData) const;

	FNeonAIHatredPerceivedDelegate& GetOnHatredPerceivedDelegate() { return OnHatredPerceivedEvent; }

	FNeonAIHatredPerceivedDynamicDelegate& GetOnHatredPerceivedDynamicDelegate() { return OnHatredPerceivedDynamicEvent; }

	const TArray<FNeonAIHatredBucket>& GetHatredBuckets() const { return HatredBuckets; };

	// 获取仇恨目标更改事件
	FNeonAIHatredTargetChangeDelegate& GetOnHatredTargetChangeDelegate() { return OnHatredTargetChangeEvent; }
	
	// 是否有仇恨目标筛选器
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	bool HasHatredTargetFilters() const { return HatredConfigPtr && !RuntimeHatredTargetFilters.IsEmpty(); }
	
	// 检查Actor是否通过仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	bool IsActorPassHatredTargetFilter(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const;
	
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void AddHatredTargetFilter(UNeonAIHatredTargetFilterBase* Filter);
	
	// 阻塞所有仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void BlockAllHatredTargetSelection(float BlockTime = -1.f);

	// 解除所有仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void UnblockAllHatredTargetSelection();

protected:
	// 获取或创建仇恨分数实例
	FNeonAIHatredScoreInstance* GetOrCreateHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor, const bool bCanCreate = true);

	// 移除仇恨分数实例
	bool RemoveHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor);

	// 清空仇恨桶
	void CleanUpHatredBuckets();
	
	// 初始化仇恨桶
	void InitializeHatredBuckets();

	// 更新仇恨桶
	void TickHatredBuckets(const float DeltaTime);

	// 尝试更新最高仇恨分数实例
	bool TryUpdateHighestHatredScoreInstanceInBuckets();

	// 当最高仇恨目标发生变化
	void OnHighestHatredTargetActorChange(const FNeonAIHatredTargetRuntimeData& OldHatredTargetData, const FNeonAIHatredTargetRuntimeData& NewHatredTargetData);

	// 感知信息更新事件是否有效
	bool IsPerceptionUpdateInfoValid(const FActorPerceptionUpdateInfo& UpdateInfo);

	// 加工感知信息更新事件
	void ProcessPerceptionUpdateInfo(const FActorPerceptionUpdateInfo& UpdateInfo);

	// 处理仇恨标签感知更新事件
	void OnReceiveHatredTagPerceptionUpdateInfo(const FGameplayTag& HatredTag, const FActorPerceptionUpdateInfo& UpdateInfo);
	
	void DebugHatredBuckets() const;
	
	// 刷新仇恨目标筛选器
	UFUNCTION(BlueprintNativeEvent)
	void TickHatredTargetFilters(const float DeltaTime);

protected:
	UPROPERTY(Transient)
	TArray<FNeonAIHatredBucket> HatredBuckets;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hatred|Bucket")
	TObjectPtr<UNeonAIHatredConfig> HatredConfigPtr;

	double LastHatredBucketBroadcastTimeStamp = 0;

	TMap<FGameplayTag, int32> HatredTagToConfigIndexMap;
	
	TMap<FAISenseID, FNeonAIHatredTagObserveMap> SenseIDToHatredTagMap;

	FNeonAIHatredPerceivedDynamicDelegate OnHatredPerceivedDynamicEvent;
	FNeonAIHatredPerceivedDelegate OnHatredPerceivedEvent;

	UPROPERTY(Transient)
	FNeonAIHatredTargetLostRuntimeInfo LastTargetLostInfo;

	// 最高仇恨目标发生变化事件，新旧TargetActor可能相同
	UPROPERTY(BlueprintAssignable)
	FNeonAIHatredTargetChangeDelegate OnHatredTargetChangeEvent;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonAIHatredTargetFilterBase>> RuntimeHatredTargetFilters;
	
private:
	UPROPERTY(Transient)
	FNeonAIHatredTargetRuntimeData LastHighestHatredTargetRuntimeData;
	float LastHatredTargetChooseTimeStamp = 0.f;
	uint8 bForceTryGetNewHighestHatredScoreInstance : 1;

	uint8 bCleanedUp : 1 = false;
	uint8 bHatredBucketInitialized : 1 = false;
	
#pragma endregion

#pragma region [ActorPool]

public:
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType) override;
#pragma endregion 
};
