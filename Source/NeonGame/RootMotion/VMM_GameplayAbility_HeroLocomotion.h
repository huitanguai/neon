
#pragma once

#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "VMM_GameplayAbility_HeroLocomotion.generated.h"


//For Hero Locomotion ： avoid influence AI Locomotion
UCLASS()
class NEONGAME_API UVMM_GameplayAbility_HeroLocomotion : public UVMM_GameplayAbility_Locomotion
{
	GENERATED_BODY()

public:
	
	/** Response movement direction changed callback from movement component - LocallyControlled */
	virtual void ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp) override;

#pragma region Chooser

	virtual FChooserFilterParameters GetChooserFilterParameters(ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection) override;

#pragma endregion

#pragma region Pivot

protected:

	/** 缓存的小角度折返判断结果 */
	struct FCachedSmallAnglePivotData
	{
		bool bIsSmallAnglePivot = false;      // 是否为小角度折返
		float AngleDiff = 0.f;                // 当前角度差
		float InputTimeInterval = 0.f;        // 输入时间间隔
		uint64 CachedFrame = 0;               // 缓存的帧号（用于失效检测）

		// 重置缓存数据
		void Reset()
		{
			bIsSmallAnglePivot = false;
			AngleDiff = 0.f;
			InputTimeInterval = 0.f;
			CachedFrame = 0;
		}

		// 检查缓存是否有效（同一帧内有效）
		bool IsValid() const
		{
			return CachedFrame == GFrameCounter;
		}
	};

	FCachedSmallAnglePivotData CachedSmallAnglePivotData;
	
	// Get Pivot Interval Type
	FGameplayTag GetPivotIntervalTypeTag(const FGameplayTag& InGait) const;

	/** Update play pivot animation */
	virtual bool UpdateMovementPivot(const float InDeltaSeconds = 0.f, ECardinalDirection* InLastDirection = nullptr) override;
	
#pragma endregion

#pragma region Jump

	/** Get jump animation parameters */
	virtual const FLocomotionParams* GetJumpParams(const ELocomotionStatus InStatus, float& InStartPosition) override;

#pragma endregion
	
};
