#pragma once

#include "GameFramework/Actor.h"
#include "NeonBeaconData.h"
#include "Curves/CurveFloat.h"
#include "Math/Axis.h"
#include "UltimateTrain/UltimateLaunchInstanceBase.h"
#include "NeonStageMissileBase.generated.h"


class USphereComponent;
class USkeletalMeshComponent;
class UNiagaraComponent;
class UProjectileMovementComponent;
class UNeonStageMissileDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStageMissileStateChange,ANeonStageMissileBase*,MissileInstance,ENeonMissileStage,NewState);

UCLASS()
class NEONGAME_API ANeonStageMissileBase : public AUltimateLaunchInstanceBase
{
    GENERATED_BODY()

public:
    ANeonStageMissileBase();

    virtual void Tick(float DeltaTime) override;
    virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable)
	void LaunchMissile(AActor* InHomingBeacon, const FVector& InHomingPoint);

#pragma region Stage Func
public:
	/** 初始化准备阶段 多播*/
	UFUNCTION(NetMulticast, Reliable)
	void InitReadyStage(FVector InHomingPoint, bool bLastOne=true);
	
	// 状态变化多播函数
	UFUNCTION(NetMulticast, Reliable)
	void OnStageChanged(ENeonMissileStage MissileStage, FVector PrevPosition=FVector::ZeroVector);

	/** 初始化发射阶段 多播*/
	UFUNCTION(BlueprintNativeEvent)
	void SetLaunchStage(FVector InitVelocity);
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetLaunchStage();

    /** 初始化起飞阶段 多播*/
    UFUNCTION(BlueprintNativeEvent)
    void SetAscendStage();
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetAscendStage();

    /** 设置巡航阶段目标 */
    UFUNCTION(BlueprintNativeEvent)
    void SetCruiseStage(FVector PrevPosition);
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetCruiseStage();

    /** 设置过渡阶段目标 */
	UFUNCTION(BlueprintNativeEvent)
	void SetDiveStage(FVector PrevPosition);
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetDiveStage(FVector PrevPosition);

	/** 设置降落阶段目标 */
	UFUNCTION(BlueprintNativeEvent)
	void SetDescendStage();
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetDescendStage();

	/** 接近目标的阶段 */
	UFUNCTION(BlueprintNativeEvent)
	void SetToCompleteStage();
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetToCompleteStage();

	/** 设置完成参数 */
	UFUNCTION(BlueprintNativeEvent)
	void SetCompleteStage();
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetCompleteStage();

	/** 设置回收参数 */
	UFUNCTION(BlueprintNativeEvent)
	void SetRecycleStage();
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptSetRecycleStage();
#pragma endregion

#pragma region Tick Function for each stage
public:
	// AS not support call the c++ super method
	/** 准备逻辑 */
	UFUNCTION(BlueprintNativeEvent)
	void ReadyStageTick(float DeltaTime);
	
	/** 发射逻辑 */
	UFUNCTION(BlueprintNativeEvent)
	void LaunchStageTick(float DeltaTime);
	
    /** 起飞逻辑 */
	UFUNCTION(BlueprintNativeEvent)
    void AscendStageTick(float DeltaTime);
    
    /** 巡航逻辑 */
	UFUNCTION(BlueprintNativeEvent)
    void CruiseStageTick(float DeltaTime);

    /** 巡航过渡 */
	UFUNCTION(BlueprintNativeEvent)
    void ToDiveStageTick(float DeltaTime);

    /** 俯冲逻辑 */
	UFUNCTION(BlueprintNativeEvent)
    void DescendStageTick(float DeltaTime);

    /** 降落过渡 */
	UFUNCTION(BlueprintNativeEvent)
	void ToCompleteStageTick(float DeltaTime);

	/** 完成阶段*/
	UFUNCTION(BlueprintNativeEvent)
	void CompleteStageTick(float DeltaTime);

	/** 回收阶段 */
	UFUNCTION(BlueprintNativeEvent)
	void RecycleStageTick(float DeltaTime);
#pragma endregion

public:
    /** 计算当前阶段进度 */
	UFUNCTION(BlueprintCallable)
    float CalcuStageProgess(FVector SourcePoint, FVector TargetPoint, bool bOnlyXY=false, float DistThre=100.0f);
    
    UFUNCTION(BlueprintCallable)
    void SendMissileMessage(ENeonMissileStage InMissileStage);

    /** 根据进度获取比例*/
	UFUNCTION(BlueprintCallable)
    float GetRatioFromCurve(const FRuntimeFloatCurve& InCurve, float InProgress) const;

	/** 判断是否飞越目标 */
	UFUNCTION(BlueprintCallable)
	bool IsPassedTarget(const FVector& Source, const FVector& Target, const FVector& CurrentPos);

    /** 获取当前阶段 */
	UFUNCTION(BlueprintCallable)
    ENeonMissileStage GetCurrentStage() const { return CurrentStage; }

	UFUNCTION(BlueprintCallable)
	void StopMissileEngine();

	/** 导弹销毁终极逻辑 */
	UFUNCTION(BlueprintCallable)
	void OnMissileRecycle();

	/** 计算发射初速度 不同的导弹发射速度/方向会有区别, 需要单独计算 */
	UFUNCTION(BlueprintNativeEvent)
	FVector CalculateLaunchVelocity();

	/** 设置SkeleMesh的指定轴朝向速度方向*/
	UFUNCTION(BlueprintCallable)
	void SetSkeleMeshFaceToVelocity(EAxis::Type Axis);

	/** 获取跟随速度的SkeleMesh转向*/
	UFUNCTION(BlueprintCallable)
	FRotator GetVelocityDirection(EAxis::Type Axis);

	UFUNCTION(BlueprintCallable)
	void RefreshMeshFaceToVelocity(float DeltaTime);

	/** 触发导弹回收逻辑, 外部调用 */
	UFUNCTION(BlueprintCallable)
	void StartRecycleMissile();

	/** 获取当前阶段进度 */
	float GetCurrentStageProgress() const;

	/** 获取骨骼网格体的缩放 */
	float GetSkeleMeshScale() const;

	/** 绘制调试信息 */
	void DrawDebugInfo(FVector Direction);
	
	
	//临时
	UFUNCTION(BlueprintCallable)
	void SetTrainBaseActor(AActor* InTrainBase);
	
#pragma region Base
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<USkeletalMeshComponent> SkeleMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	/** 导弹飞行配置DA */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	TObjectPtr<UNeonStageMissileDataAsset> MissileConfig;

	/** 绘制调试信息 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config")
	bool bDrawDebug = false;
#pragma endregion Base

#pragma region Replicate
public:
	/** 缓存制导信标实例, 开启移动复制, 仅在权威端设置位置 */
	UPROPERTY(Replicated, BlueprintReadWrite)
	TWeakObjectPtr<AActor> HomingBeacon;

	// 当前飞行阶段
	UPROPERTY(Replicated, BlueprintReadWrite)
	ENeonMissileStage CurrentStage = ENeonMissileStage::None;

	/** 当前阶段进度 */
	UPROPERTY(Replicated, BlueprintReadWrite)
	float StageProgress;

	/** 导弹所属玩家的Index */
	UPROPERTY(Replicated, BlueprintReadWrite)
	int64 PlayerUID = 1;

	/** 最终目标落点位置 */
	UPROPERTY(BlueprintReadWrite)
	FVector HomingPoint = FVector::ZeroVector;
	
	//临时
	UPROPERTY(Replicated, BlueprintReadWrite)
	TObjectPtr<AActor> TrainBase;

#pragma endregion Replicate

public:
	UPROPERTY(BlueprintAssignable)
	FOnStageMissileStateChange OnStageMissileStateChange;
	
	// 是否为最后一枚导弹
	UPROPERTY(BlueprintReadWrite)
	bool bIsLastOne = true;

	// 前序位置
	UPROPERTY(BlueprintReadWrite)
	FVector PrevLocation = FVector::ZeroVector;

	/** Instigator是否为主控客户端 */
	bool bIsInstigatorLocalControlled = false;

#pragma region 转向优化
public:
	/**
	 * 生成一个带有翻滚的平滑转弯贝塞尔曲线路径
	 *
	 * @param PrevPoint         转弯的起始点 (P0)
	 * @param ToDivePoint       转弯的结束点 (P3)
	 * @param HoriStretchRatio  P1点水平延长比例
	 * @param VertStretchRatio  P2点Z轴延长比例
	 * @return                  生成的路径点数组，包含每个点的位置和朝向
	 */
	UFUNCTION(BlueprintCallable, Category = "NavPath")
	TArray<FVector> GenerateNavPathPoint(const FVector& PrevPoint, const FVector& ToDivePoint, float HoriStretchRatio=0.3, float VertStretchRatio=0.3, int32 NumPoints=8);

	/** 获取下一个导航点*/
	UFUNCTION(BlueprintCallable, Category = "NavPath")
	bool GetNextNavPoint(FVector& OutPoint);

	/** 获取前序导航点 */
	UFUNCTION(BlueprintCallable, Category = "NavPath")
	bool GetPrevPoint(FVector& OutPoint) const;
	
	/** 路径规划算法: 获取下一个目标点*/
	UFUNCTION(BlueprintCallable, Category = "NavPath")
	FVector FindPathFollowingTarget();

	/** 导航路点数组 */
	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> NavigationPathPoints;

	/** 当前路径点索引*/
	UPROPERTY(BlueprintReadWrite)
	int32 CurrentPointIndex = 1;

	/** 路径起点 */
	UPROPERTY(BlueprintReadWrite)
	FVector PathStartLocation;
#pragma endregion
};