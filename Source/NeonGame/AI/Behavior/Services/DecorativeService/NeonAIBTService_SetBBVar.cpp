#include "NeonAIBTService_SetBBVar.h"

#include "BlackboardKeyType_GameplayTag.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Int.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Rotator.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_SetBBVar::UNeonAIBTService_SetBBVar()
{
	NodeName = "SetBBVar";
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = false;

	DirectVector = FVector::ZeroVector;
	bClearValue = false;
	bClearValueWhenInactive = false;
	bRevertCachedValueWhenInactive = true;
}

void UNeonAIBTService_SetBBVar::InitializeFromAsset(UBehaviorTree& Asset)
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
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Can't initialize task: %s, make sure that behavior tree specifies blackboard asset!"), *GetName());
	}
}

void UNeonAIBTService_SetBBVar::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (!bSkipBecomeRelevant)
	{
		Super::OnBecomeRelevant(OwnerComp, NodeMemory);
		SetBlackBoardVal(OwnerComp, NodeMemory);
	}
}

void UNeonAIBTService_SetBBVar::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (!bSkipCeaseRelevant)
	{
		Super::OnCeaseRelevant(OwnerComp, NodeMemory);
		RevertBlackBoardVal(OwnerComp, NodeMemory);
	}
}

uint16 UNeonAIBTService_SetBBVar::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_SetBBVarMemory);
}

void UNeonAIBTService_SetBBVar::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_SetBBVarMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_SetBBVar::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_SetBBVarMemory>(NodeMemory, CleanupType);
}

bool UNeonAIBTService_SetBBVar::SetBlackBoardVal(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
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

	// 缓存黑板值
	if (bRevertCachedValueWhenInactive)
	{
		if (FNeonAIBTService_SetBBVarMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_SetBBVarMemory>(NodeMemory))
		{
			if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
			{
				MyMemory->CachedObjectPtr = BB->GetValue<UBlackboardKeyType_Object>(SourceBBKey.GetSelectedKeyID());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Float::StaticClass())
			{
				MyMemory->CachedFloat = BB->GetValue<UBlackboardKeyType_Float>(SourceBBKey.GetSelectedKeyID());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
			{
				MyMemory->CachedVector = BB->GetValue<UBlackboardKeyType_Vector>(SourceBBKey.GetSelectedKeyID());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Bool::StaticClass())
			{
				MyMemory->CachedBool = BB->GetValue<UBlackboardKeyType_Bool>(SourceBBKey.GetSelectedKeyID());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
			{
				MyMemory->CachedInt = BB->GetValue<UBlackboardKeyType_Int>(SourceBBKey.GetSelectedKeyID());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_GameplayTag::StaticClass())
			{
				MyMemory->CachedGameplayTag = BB->GetValue<UBlackboardKeyType_GameplayTag>(SourceBBKey.GetSelectedKeyID());
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT(" Unsupported0 TargetBBKey.KeyName=%s"),*TargetBBKey.SelectedKeyName.ToString());
			}
		}
	}
	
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
			BB->SetValue<UBlackboardKeyType_Bool>(TargetBBKey.GetSelectedKeyID(), DirectFloat > 0 ? true : false);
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
			BB->SetValue<UBlackboardKeyType_Enum>(TargetBBKey.GetSelectedKeyID(), DirectFloat);
		}
		else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
		{
			BB->SetValue<UBlackboardKeyType_Int>(TargetBBKey.GetSelectedKeyID(), DirectFloat);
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

bool UNeonAIBTService_SetBBVar::RevertBlackBoardVal(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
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
	if (bClearValueWhenInactive)
	{
		BB->ClearValue(TargetBBKey.GetSelectedKeyID());
	}
	else if (bRevertCachedValueWhenInactive)
	{
		if (FNeonAIBTService_SetBBVarMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_SetBBVarMemory>(NodeMemory))
		{
			if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Object>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedObjectPtr.Get());
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Float::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Float>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedFloat);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Vector>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedVector);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Bool::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Bool>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedBool);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_Int::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_Int>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedInt);
			}
			else if (TargetBBKey.SelectedKeyType == UBlackboardKeyType_GameplayTag::StaticClass())
			{
				BB->SetValue<UBlackboardKeyType_GameplayTag>(TargetBBKey.GetSelectedKeyID(), MyMemory->CachedGameplayTag);
			}
			MyMemory->Reset();
		}
	}
	return bRet;
}