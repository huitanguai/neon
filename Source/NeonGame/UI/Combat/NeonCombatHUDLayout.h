// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Curves/CurveVector.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/RetainerBox.h"
#include "Character/NeonCharacterDefines.h"
#include "UMGExtCore/UMGExtUserWidget.h"
#include "NeonCombatHUDLayout.generated.h"

class AActor;
class ALyraCharacter;
class ULyraCameraComponent;
//struct FGameplayTag;


//DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGameplayEffectTagCountChanged, const FGameplayTag, int32);

USTRUCT(BlueprintType)
struct FStateCameraAffectData
{
	GENERATED_USTRUCT_BODY()

	//位置偏移
	UPROPERTY(EditAnywhere)
	FVector2D OffsetPos{ 0.f, 0.f };

	//缩放偏移
	UPROPERTY(EditAnywhere)
	FVector2D OffsetScale{ 0.f, 0.f };

	//偏移混合时间
	UPROPERTY(EditAnywhere)
	float BlendTime{ 0.f };

	// 骨骼位置变化缩放系数
	UPROPERTY(EditAnywhere)
	FVector2D BoneVaryScale{ 0.f, 1.f };

	// 骨骼位置变化缩放系数X值的增值参考值（角度是摄像机和角色的方向的夹角）
	UPROPERTY(EditAnywhere)
	float BoneVaryScaleXAddRValueWithAngle{ 0.f };

	// 摄像机变化率引起的位置变化死区X--Yaw死区， Y--Pitch死区
	UPROPERTY(EditAnywhere)
	FVector2D MovePosCameraCRDeadZone{ 0.3f, 0.3f };
	
	// 摄像机变化率引起的位置变化移动X--Yaw， Y--Pitch
	UPROPERTY(EditAnywhere)
	FVector2D MovePosCRWithCamera{ -10.f, 10.f };

	// 摄像机变化率引起的位置最大范围
	UPROPERTY(EditAnywhere)
	FVector2D MoveMaxPosWithCamera{ 100.f, 100.f };

	// 摄像机变化率引起的旋转死区X--Yaw死区， Y--Pitch死区
	UPROPERTY(EditAnywhere)
	FVector2D RotatorCameraCRDeadZone{ 3.0f, 5.f };

	//摄像机变化率引起的旋转变化X--Yaw， Y--Pitch
	UPROPERTY(EditAnywhere)
	FVector2D RotatorCRWithCamera{ -0.3f, 0.1f };

	// 摄像机变化率引起的旋转最大范围X--Yaw， Y--Pitch
	UPROPERTY(EditAnywhere)
	FVector2D RotatorMaxWithCamera{ 0.5f, 0.3f };

	//弹簧劲度系数
	UPROPERTY(EditAnywhere)
	float Stiffness{ 5.f };

	//弹簧阻尼比
	UPROPERTY(EditAnywhere)
	float CriticalDampingFactor{ 0.5f };

	//物体的重量
	UPROPERTY(EditAnywhere)
	float Mass{ 1.f };
	
	//目标点本身的速度
	UPROPERTY(EditAnywhere)
	float TargetVelocityAmount{ 1.f };
};


UCLASS(Blueprintable)
class UNeonCombatHUDLayout : public UUMGExtUserWidget
{
	GENERATED_BODY()

public:
	UNeonCombatHUDLayout(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeDestruct() override;
	
public:

	void InitValues();

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd);

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnAffectTagChangeEvent(const FGameplayTag Tag, bool IsAiming);

	UFUNCTION(BlueprintImplementableEvent)
	void OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetIsShowCombat(bool bValue);

	TWeakObjectPtr<ALyraCharacter> CombatHUDCharacter;

	// 相对位置的插槽名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Param")
	FName BoneName = TEXT("pelvis");

	// 偏移最大范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Param")
	FVector2D BoneOffsetRangeMax;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FName RetainerParamName_H{ TEXT("HorizontalPerspectiveScale") };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FName RetainerParamName_V{ TEXT("VerticalPerspectiveScale") };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FGameplayTag DefaultCameraUseTag;

	// 镜头后处理配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Param)
	TMap<FGameplayTag, FStateCameraAffectData> CameraAffectData;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<URetainerBox> RetainerBox_3DHUD{ nullptr };
	
private:
	bool RegisterChangedEvent();

	void UnRegisterChangedEvent(APawn* Pawn);

	TMap<FGameplayTag, FDelegateHandle> TagHandles;

	bool HasDiff = false;
	FWidgetTransform InitTransform;
	FVector DiffOffset;	
	FGameplayTag CurUseTag;
	FGameplayTag PreUseTag;


	float CameraYawBlendTimeScale;
	float YawHasRevertTime;
	float UseTagBlendTime;
	float UseTagBlendTimeScale;
	FVectorSpringState CameraSpringState;
	FVector PreCameraEuler{ 0.f, 0.f, 0.f };
	FVector CurDiffCameraEuler{ 0.f, 0.f, 0.f };
};
