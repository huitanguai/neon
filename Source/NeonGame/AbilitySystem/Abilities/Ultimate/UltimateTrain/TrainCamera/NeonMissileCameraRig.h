#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "UltimateTrainCamerData.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "NeonMissileCameraRig.generated.h"


class UUltimateTrainCameraConfig;
class USpringArmComponent;
class UNeonStageMissileDataAsset;
struct FMissileLaunchEvent;
class ANeonTrainCarriageBase;

/** 导弹跟随镜头基类 用于多阶段导弹 */
UCLASS()
class NEONGAME_API ANeonMissileCameraRig : public AActor
{
	GENERATED_BODY()
	friend UCustomUltimateTrainCameraLogicBase;
public:
	ANeonMissileCameraRig();

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

	
	// 初始化车厢
	UFUNCTION(BlueprintCallable)
	void InitData(ANeonTrainCarriageBase* TrainCarriage,FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle);
	
	UFUNCTION(BlueprintCallable)
	void SetCameraConfig(UUltimateTrainCameraConfig* NewCameraConfig);
	
	/** 附着到目标 */
	void AttachToTarget(AActor* TargetActor, USceneComponent* SKMComp, FName SocketName);

	void DetachFromTarget();

	UFUNCTION(BlueprintPure)
	bool IsSectionFocusDataValid(const FUltimateTrainCameraSectionData& CheckData)const;
	
	void OnLaunchMissile();
	
	UFUNCTION(BlueprintCallable)
	void OnLaunchComplete();
	
	UFUNCTION(BlueprintCallable)
	void SetPlayerUID(const int64 NewPlayerUID)
	{
		PlayerUID = NewPlayerUID;
	}
	UFUNCTION(BlueprintCallable)
	ANeonTrainBase* GetTarinBase() const{return Cast<ANeonTrainBase>(GetOwner()); }

	UFUNCTION(BlueprintCallable)
	FText GetSkillDescribeString();
	
private:
	bool GetAnimationTransformAtProgress(const FSoftObjectPath& AnimationPath, float Progress, FTransform& OutTransform);

	bool GetAnimationFOVAtProgress(const FSoftObjectPath& AnimationPath, float Progress, float& OutFOV);
	
	UFUNCTION()
	void ClosePreviewWidget();
	UFUNCTION()
	void UpdateCapture();
public:
	// 相机组件
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<class USceneCaptureComponent2D> CaptureComponent2D;

	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;

#pragma region Config
	/*/** 导弹飞行配置DA #1#
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UNeonStageMissileDataAsset> MissileConfig;*/

	/** 绘制调试信息 */
	UPROPERTY(EditAnywhere, Category = "Config")
	bool bDrawDebug = false;

	/** capture间隔 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float CaptureInterval = 0.03;
#pragma endregion
	
protected:
	UPROPERTY(BlueprintReadOnly,Transient)
	TObjectPtr<UUltimateTrainCameraConfig> CameraConfig;
	
	UPROPERTY(BlueprintReadOnly,Transient)
	TObjectPtr<ANeonTrainCarriageBase> OwnerCarriage;
	
	UPROPERTY(Transient)
	TObjectPtr<UCustomUltimateTrainCameraLogicBase> CustomLogicObject;
	UPROPERTY(Transient)
	FTimerHandle TimerHandle;
	UPROPERTY(Transient)
	FTrainLaunchPolicyInstanceHandle PolicyInstanceHandle;
private:
	/** 已附着目标 */
	UPROPERTY(Transient)
	TObjectPtr<AActor> AttachedTarget;

	// 是否已销毁UI
	bool bAlreadyDestroyWidget = false;

	FTransform SmoothedWorldTransform;

	UPROPERTY(Transient)
	FUltimateTrainCameraSectionData CurrentCameraSectionData;
	UPROPERTY(Transient)
	FUltimateTrainCameraSectionData PreNextSectionData;
	UPROPERTY(Transient)
	TObjectPtr<AActor> CurrentFocusActor;;
	
	
	
	
	bool bHasSmoothedWorldTransform = false;
	float CurrentTime = 0.f;
	float CurrentProgress = 0.f;
	int64 PlayerUID;
};