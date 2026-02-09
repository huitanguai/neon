// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonAIBTTask_SetBBVar.h"
#include "EnvironmentQuery/EnvQueryManager.h"
#include "Tools/NeonLogSetting.h"

EBTNodeResult::Type UNeonAIBTTask_SetBBVar::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	SetBlackBoardVal(OwnerComp);
	return EBTNodeResult::Succeeded;
}

bool UNeonAIBTTask_SetBBVar::SetBlackBoardVal(UBehaviorTreeComponent& OwnerComp) const
{
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (BB == nullptr)
	{
		return false;
	}

	if (TargetBBKey.IsNone())
	{
		return false;
	}

	bool bRet = true;

	if (bClearValue)
	{
		BB->ClearValue(TargetBBKey.GetSelectedKeyID());
		return bRet;
	}

	if (!SourceBBKey.IsNone())
	{
		if (TargetBBKey.SelectedKeyType == SourceBBKey.SelectedKeyType)
		{
			if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Object>(TargetBBKey.GetSelectedKeyID(),
														BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID()));
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Float::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Float>(TargetBBKey.GetSelectedKeyID(),
													   BB->GetValue<UBlackboardKeyType_Float>(SourceBBKey.GetSelectedKeyID()));
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Vector>(TargetBBKey.GetSelectedKeyID(),
														BB->GetValue<UBlackboardKeyType_Vector>(SourceBBKey.GetSelectedKeyID()));
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Bool::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Bool>(TargetBBKey.GetSelectedKeyID(),
													  BB->GetValue<UBlackboardKeyType_Bool>(SourceBBKey.GetSelectedKeyID()));
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Int>(TargetBBKey.GetSelectedKeyID(),
													 BB->GetValue<UBlackboardKeyType_Int>(SourceBBKey.GetSelectedKeyID()));
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT(" Unsupported0 TargetBBKey.KeyName=%s, SourceBBKey.KeyName=%s"),*TargetBBKey.SelectedKeyName.ToString(), *SourceBBKey.SelectedKeyName.ToString());
				bRet = false;
			}
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
		{
			if (SourceBBKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
			{
				if (Cast<AActor>(BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID())) != nullptr)
				{
					AActor* SourceActor = Cast<AActor>(BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID()));
					BB->SetValue<UBlackboardKeyType_Vector>(TargetBBKey.GetSelectedKeyID(), SourceActor->GetActorLocation());
				}
				//else if (Cast<UAICoverPoint>(BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID())) != nullptr)
				//{
				//	UAICoverPoint* CoverPoint = Cast<UAICoverPoint>(BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID()));
				//	BB->SetValue<UBlackboardKeyType_Vector>(TargetBBKey.GetSelectedKeyID(), CoverPoint->Location);
				//}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT(" Unsupported1 TargetBBKey.KeyName=%s, SourceBBKey.KeyName=%s"),*TargetBBKey.SelectedKeyName.ToString(), *SourceBBKey.SelectedKeyName.ToString());
				bRet = false;
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT(" Unsupported2 TargetBBKey.KeyName=%s, SourceBBKey.KeyName=%s"),*TargetBBKey.SelectedKeyName.ToString(),*SourceBBKey.SelectedKeyName.ToString());
			bRet = false;
		}
	}
	else
	{
		if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Bool::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Bool>(TargetBBKey.GetSelectedKeyID(), DirectInt > 0 ? true : false);
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Float::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Float>(TargetBBKey.GetSelectedKeyID(), DirectVector.X);
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Vector>(TargetBBKey.GetSelectedKeyID(), DirectVector);
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Enum::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Enum>(TargetBBKey.GetSelectedKeyID(), DirectInt);
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Int>(TargetBBKey.GetSelectedKeyID(), DirectInt);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT(" Unsupported3 TargetBBKey.KeyName=%s, SourceBBKey.KeyName=%s"),
				 *TargetBBKey.SelectedKeyName.ToString(),
				 *SourceBBKey.SelectedKeyName.ToString());
			bRet = false;
		}
	}

	return bRet;
}
