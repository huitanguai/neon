// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Tasks/NeonBTTaskNode.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/Blackboard/BlackboardKeyAllTypes.h"
#include "Tools/NeonLogSetting.h"
#include "NeonAIBTTask_SetBBVar.generated.h"

UCLASS(DisplayName="SetBBVar", Category="NeonAI")
class UNeonAIBTTask_SetBBVar : public UNeonBTTaskNode
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector TargetBBKey;

	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector SourceBBKey;

	// Integer Value
	UPROPERTY(EditAnywhere)
	int DirectInt = 0;

	// Vector or Float(X) value
	UPROPERTY(EditAnywhere)
	FVector DirectVector;

	UPROPERTY(EditAnywhere)
	bool bClearValue = false;

	UNeonAIBTTask_SetBBVar(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
	{
		bNotifyTick = true;
		bNotifyTaskFinished = true;
		bCreateNodeInstance = true;
		SourceBBKey.AllowNoneAsValue(true);
	}

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override
	{
		Super::InitializeFromAsset(Asset);

		UBlackboardData* BBAsset = Asset.BlackboardAsset;
		if (BBAsset)
		{
			TargetBBKey.ResolveSelectedKey(*BBAsset);
			SourceBBKey.ResolveSelectedKey(*BBAsset);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAI, Warning, TEXT("Can't initialize task: %s, make sure that behavior tree specifies blackboard asset!"), *GetName());
		}
	}

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	bool SetBlackBoardVal(UBehaviorTreeComponent& OwnerComp) const;

	virtual FString GetStaticDescription() const override
	{
		FString Ret = TargetBBKey.SelectedKeyName.ToString();
		if (bClearValue)
		{
			return  FString::Printf(TEXT("Clear %s"), *TargetBBKey.SelectedKeyName.ToString());
		}

		if (!SourceBBKey.IsNone())
		{
			Ret = FString::Printf(TEXT("%s = %s"), *TargetBBKey.SelectedKeyName.ToString(), *SourceBBKey.SelectedKeyName.ToString());
		}
		else
		{
			if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Bool::StaticClass())
			{
				Ret = FString::Printf(TEXT("%s = %s"), *TargetBBKey.SelectedKeyName.ToString(), DirectInt > 0 ? TEXT("true") : TEXT("false"));
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Float::StaticClass())
			{
				Ret = FString::Printf(TEXT("%s = %f"), *TargetBBKey.SelectedKeyName.ToString(), DirectVector.X);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
			{
				Ret = FString::Printf(TEXT("%s = %s"), *TargetBBKey.SelectedKeyName.ToString(), *DirectVector.ToCompactString());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
			{
				Ret = FString::Printf(TEXT("%s = %d"), *TargetBBKey.SelectedKeyName.ToString(), DirectInt);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Enum::StaticClass())
			{
				Ret = FString::Printf(TEXT("%s = %d"), *TargetBBKey.SelectedKeyName.ToString(), DirectInt);
			}
			else
			{
				Ret = FString::Printf(TEXT("%s = Invalid"), *TargetBBKey.SelectedKeyName.ToString());
			}
		}
		return Ret;
	}

};
