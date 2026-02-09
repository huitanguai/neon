// VMM_NEON_AI_AnimInstance.h
#pragma once

#include "CoreMinimal.h"
#include "VMM_AnimInstance.h"

#include "Animation/AnimExecutionContext.h"     // FAnimUpdateContext
#include "Animation/AnimNodeReference.h"        // FAnimNodeReference
// #include "Animation/IBoneReferenceSkeletonProvider.h"

#include "NeonMonster_AnimInstance.generated.h"

class APawn;
class ACharacter;
class USkeleton;
class UAnimSequence;
class UAnimMontage;

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UNeonMonster_AnimInstance : public UVMM_AnimInstance
{
	GENERATED_BODY()
	//IK

public:
	UNeonMonster_AnimInstance();

	// =========================
	// 1) Owner 获取（等价 GetAICharacterBP）
	// =========================
	UFUNCTION(BlueprintPure, Category="Owner")
	ANeonAICharacter* GetAICharacterBP() const;

	// =========================
	// 2) 坡度计算（等价 CalculateSlopeAngle）
	//    ⚠️ 这个函数包含 Trace：只能在 GameThread 的 Update 里跑
	// =========================
	UFUNCTION(BlueprintCallable, Category="Locomotion|Slope")
	void CalculateSlopeAngle();
	
	virtual void NativeBeginPlay() override;
	// virtual void BlueprintBeginPlay() override;
	// =========================
	// 3) Anim Node Functions（等价你图里的 Set Sequence / Set Blend Mask）
	//    这些函数一般在“AnimGraph 节点上绑定的 Node Function”里调用
	// =========================

	// InitialSlopeUpDownSequence：ConvertToSequenceEvaluator -> SetSequence(SlopeUDSequence)
	UFUNCTION(BlueprintCallable, Category="AnimNodeFn", meta=(BlueprintThreadSafe))
	void InitialSlopeUpDownSequence(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// InitialSlopeLeftRightSequence：ConvertToSequenceEvaluator -> SetSequence(SlopeLRSequence)
	UFUNCTION(BlueprintCallable, Category="AnimNodeFn", meta=(BlueprintThreadSafe))
	void InitialSlopeLeftRightSequence(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// InitialCloseWeakpointSequence：ConvertToSequenceEvaluator -> SetSequence(CloseWeakpointSequence)
	UFUNCTION(BlueprintCallable, Category="AnimNodeFn", meta=(BlueprintThreadSafe))
	void InitialCloseWealpointSequence(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

	// InitialUpperBodyBlendMask：ConvertToLayeredBoneBlend -> SetBlendMask(PoseIndex=0, "UpperBody")
	UFUNCTION(BlueprintCallable, Category="AnimNodeFn", meta=(BlueprintThreadSafe))
	void Initial_UpperBodyBlendMask(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);

public:
	// =========================
	// 你蓝图里的资源变量（Sequence 资产）
	// =========================
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Assets|Slope")
	TObjectPtr<UAnimSequence> SlopeUDSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Assets|Slope")
	TObjectPtr<UAnimSequence> SlopeLRSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Assets|Combat")
	TObjectPtr<UAnimSequence> CloseWeakpointSequence;

	// BlendMask 名字（你图里写死 UpperBody，这里做成可配）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Assets|BlendMask")
	FName UpperBodyBlendMaskName = TEXT("UpperBody");

	// =========================
	// Slope 输出变量（对应 ABP 的变量）
	// =========================
	UPROPERTY(BlueprintReadOnly, Category="Locomotion|Slope")
	FVector ImpactNormal = FVector::UpVector;

	UPROPERTY(BlueprintReadOnly, Category="Locomotion|Slope")
	float RawPitchAngle = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="Locomotion|Slope")
	float RawRollAngle = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="Locomotion|Slope")
	float SlopeUDExplicitTime = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="Locomotion|Slope")
	float SlopeLRExplicitTime = 0.f;

	// =========================
	// Trace / Mapping 参数（从蓝图节点常量迁移）
	// =========================
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Trace")
	float TraceStartZ = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Trace")
	float TraceEndZ = -200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Trace")
	float TraceRadius = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Trace")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	// Pitch：ACOSd 后做偏移（图里像是 +90/-90，这里做可调）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Mapping")
	float PitchAngleOffset = -90.f;

	// MapRangeClamped：Pitch (-90..90)->(0..1)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Mapping")
	float PitchInMin = -90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Mapping")
	float PitchInMax = 90.f;

	// Roll MapRangeClamped：图里是 (90..0)->(0..1)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Mapping")
	float RollInA = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion|Slope|Mapping")
	float RollInB = 0.f;

protected:
	// AnimInstance 生命周期
	virtual void NativeInitializeAnimation() override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;
	


public:
	// =========================
	// IBoneReferenceSkeletonProvider
	// =========================
	virtual USkeleton* GetSkeleton(bool& bInvalidSkeletonIsError) override;

//IK层
private:
	UPROPERTY(Transient)
	bool bLinkedIKLayer;
public:
	UFUNCTION(BlueprintCallable, Category="AnimNodeFn")
	void TryLinkIKLayer();
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="AnimLayers",
		  meta=(AllowPrivateAccess="true"))
	TSubclassOf<UAnimInstance> IKLayerABP;


//Character状态更新
	UFUNCTION(BlueprintCallable, Category="State")
	void UpdateCharacterStateData();

	UPROPERTY(BlueprintReadOnly, Category="State")
	bool bIsDeathRagdoll = false;

	UPROPERTY(BlueprintReadOnly, Category="State")
	bool bIsTargetedRotationMode = false; // 先不管：暂时 false

	UPROPERTY(BlueprintReadOnly, Category="State")
	bool bIsCloseWeakpoint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="State")
	bool bAllowCloseWeakpoint = true;
	
	//UPROPERTY(BlueprintReadOnly)
	ANeonAICharacter* AIChar = nullptr;


	// --------------------------
	// LocomotionMontages 访问接口
	// --------------------------
public:
	/** 设置指定状态的 montage 与本地 network id */
	void SetLocomotionMontage(ELocomotionStatus Status, UAnimMontage* Montage, int32 NetworkID);

	/** 获取指定状态的 <Montage, NetworkID> 对（找不到返回 {nullptr, INDEX_NONE}） */
	TPair<TObjectPtr<UAnimMontage>, int32> GetLocomotionMontagePair(ELocomotionStatus Status) const;

	/** 获取指定状态的 Montage（找不到返回 nullptr） */
	UAnimMontage* GetLastLocomotionMontage() const;

	/** 获取指定状态的 Montage（找不到返回 nullptr） */
	UAnimMontage* GetLocomotionMontage(ELocomotionStatus Status) const;

	/** 获取指定状态的本地 Network ID（找不到返回 INDEX_NONE） */
	int32 GetLocomotionMontageNetworkID(ELocomotionStatus Status) const;

	
// Look At
// https://bytedance.larkoffice.com/wiki/RrLtwTJ59i2VuHkpMP7cAcNDnUO?from=space_search  文档说明，后续如果有更新，请同步到此文档
#pragma region [Look At]
public:
	/** 动画蓝图是否允许Look At */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LookAt")
	bool bAllowAimLookAt = false;
	
	/** 动画节点是否解算Look At */
	UPROPERTY(BlueprintReadWrite, Category="State")
	bool bStartAimLookAtTarget = false;
	
	/** Look At的位置 */
	UPROPERTY(BlueprintReadWrite, Category="LookAt")
	FTransform lookAtTargetLocation = FTransform();
	
	/**
	 * 起始骨骼 (头部/瞄准点)
	 *
	 * 作用:
	 *   定义瞄准链的起点,通常是头部
	 *
	 * 仅当Use_FName_Bone_Input=False且Use_Advanced_Input_Mode=False时显示
	 *
	 * 典型骨骼:
	 *   人形角色: "head" / "neck_01"
	 *   四足动物: "head" / "skull"
	 *   机器人: "head_servo"
	 *
	 * 注意:
	 *   此骨骼是瞄准的"最前端",将最精确地对准目标
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LookAt", meta = (EditCondition = "bAllowAimLookAt", EditConditionHides))
	FName lookAtHeadBone = FName();
	
	/**
	 * 结束骨骼 (根部/锚点)
	 *
	 * 作用:
	 *   定义瞄准链的终点,通常是骨盆或胸部
	 *
	 * 仅当Use_FName_Bone_Input=False且Use_Advanced_Input_Mode=False时显示
	 *
	 * 典型骨骼:
	 *   全身瞄准: "pelvis" / "root"
	 *   上半身瞄准: "spine_01" / "chest"
	 *   颈部瞄准: "neck_01"
	 *
	 * 工作原理:
	 *   系统自动计算此骨骼到StartBone之间的所有骨骼链
	 *
	 * 推荐:
	 *   射击游戏: "spine_01"(上半身弯曲)
	 *   全方位瞄准: "pelvis"(全身参与)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LookAt", meta = (EditCondition = "bAllowAimLookAt", EditConditionHides))
	FName lookAtSpineBone = FName();

	/**
	 * 身体最大瞄准限制 (度)
	 *
	 * 作用:
	 *   限制身体骨骼链的最大旋转角度
	 *
	 * 推荐范围:
	 *   60-80度:  保守限制,身体弯曲较少
	 *   80-110度: 标准范围 (默认110)
	 *   110-140度: 宽松限制,身体大幅弯曲
	 *   140+度:   几乎无限制
	 *
	 * 工作原理:
	 *   身体链中每个骨骼的旋转受此值约束,
	 *   同时结合Look_Bending_Curve曲线分配权重
	 *
	 * 影响体现:
	 *   - 值越小: 身体越"硬",主要靠头部转动
	 *   - 值越大: 身体参与更多,更灵活
	 *
	 * 典型配置:
	 *   射击游戏(上半身瞄准): 90-110度
	 *   全方位视线追踪: 110-140度
	 *   机器人/僵硬角色: 60-80度
	 *
	 * 推荐:
	 *   人形角色: 100-120度
	 *   机械角色: 60-90度
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LookAt", meta = (EditCondition = "bAllowAimLookAt", EditConditionHides))
	float maxBodyLookatClampAngle = 0.f;
	
	/** 更新 Look At 状态和参数(如是否Look at和Look At的位置) */
	virtual void UpdateAimLookAtStatus();

	/** 动画蓝图事件：更新 Look At 状态 ，蓝图可通过调用此事件来自定义 Look At 状态 */
	UFUNCTION(BlueprintImplementableEvent, Category = "State", meta = (DisplayName = "Update Aim Look At Status"))
	void K2_UpdateAimLookAtStatus();
	
#pragma endregion

protected:
#pragma region VMM_Ability_Data
	TMap<ELocomotionStatus, TPair<TObjectPtr<UAnimMontage>, int32>> LocomotionMontages;
#pragma endregion

};
