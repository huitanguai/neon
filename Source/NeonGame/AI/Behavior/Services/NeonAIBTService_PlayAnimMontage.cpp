#include "NeonAIBTService_PlayAnimMontage.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "Engine/World.h"

UNeonAIBTService_PlayAnimMontage::UNeonAIBTService_PlayAnimMontage()
{
	bNotifyTick = true;
	bTickIntervals = true;
	//bCreateNodeInstance = true;
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	//bCallTickOnSearchStart = false;
	
	Interval = 10.f;
	RandomDeviation = 1.f;

	PlayRate = 1.f;
	StartSectionName = NAME_None;
	bServerInclude = false;
	bEnterCoolDownWhenMontageEnds = false;
	bAutoPlayAnimWhenRelevant = false;
}

void UNeonAIBTService_PlayAnimMontage::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
}

void UNeonAIBTService_PlayAnimMontage::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	FNeonAIBTService_PlayAnimMontageMemory* MyNodeMemory = CastInstanceNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory);
	float TickRemainingTime = GetNextTickRemainingTime(NodeMemory);
	// 认为仍在蒙太奇播放周期内
	if (IsInMontagePlayPeriod(OwnerComp, NodeMemory))
	{
		if (TickRemainingTime <= 0.0f)
		{
			ensureMsgf(false, TEXT("Tick Interval abnormal"));
			ScheduleNextTick(OwnerComp, NodeMemory);
		}
		// 等待RemainTime消耗再次Tick
	}
	else
	{
		MyNodeMemory->Reset();
		TryPlayAnimMontage(OwnerComp, NodeMemory);
	}
}

void UNeonAIBTService_PlayAnimMontage::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	if (bAutoPlayAnimWhenRelevant)
	{
		TryPlayAnimMontage(OwnerComp, NodeMemory);
	}
	else
	{
		ScheduleNextTick(OwnerComp, NodeMemory);
	}
}

void UNeonAIBTService_PlayAnimMontage::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	FNeonAIBTService_PlayAnimMontageMemory* MyNodeMemory = CastInstanceNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory);
	MyNodeMemory->Reset();
}

uint16 UNeonAIBTService_PlayAnimMontage::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_PlayAnimMontageMemory);
}

void UNeonAIBTService_PlayAnimMontage::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
                                                        EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_PlayAnimMontage::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory, CleanupType);
}

void UNeonAIBTService_PlayAnimMontage::TryPlayAnimMontage(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, bool bForcePlay)
{
	ANeonAIController* AIController = Cast<ANeonAIController>(OwnerComp.GetOwner());
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AIController ? AIController->GetCharacter() : nullptr);
	if (!AIController || !AICharacter)
	{
		return;
	}
	FNeonAIBTService_PlayAnimMontageMemory* MyNodeMemory = CastInstanceNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory);

	// 蓝图重载自定义动画播放条件
	if (CanPlayAnimMontage(&OwnerComp, *MyNodeMemory) == false)
	{
		return;
	}
	
	// 处理正在播放的蒙太奇
	if (IsInMontagePlayPeriod(OwnerComp, NodeMemory))
	{
		if (bForcePlay)
		{
			if (UAnimMontage* PlayingMontage = Montages[MyNodeMemory->SelectedMontageIndex].Get())
			{
				if (AICharacter->GetCurrentMontage() == PlayingMontage)
				{
					AICharacter->BroadcastPlayAnimMontage(true, PlayingMontage);
				}
			}
		}
		else
		{
			return;
		}
	}
	MyNodeMemory->Reset();
	
	int32 RandomMontageIndex = FMath::RandRange(0, Montages.Num() - 1);
	if (UAnimMontage* Montage = Montages[RandomMontageIndex].Get())
	{
		MyNodeMemory->SelectedMontageIndex = RandomMontageIndex;
		AICharacter->BroadcastPlayAnimMontage(false, Montage, PlayRate, StartSectionName, bServerInclude);
		float NextTime = FMath::FRandRange(FMath::Max(0.0f, Interval - RandomDeviation), (Interval + RandomDeviation));
		if (bEnterCoolDownWhenMontageEnds)
		{
			float MontagePlayTime = Montage->GetPlayLength() / (Montage->RateScale * PlayRate);
			NextTime += MontagePlayTime;
		}
		SetNextTickTime(NodeMemory, NextTime);
		MyNodeMemory->ExpectedAnimEndTime = NextTime + OwnerComp.GetWorld()->TimeSeconds;
	}
}

bool UNeonAIBTService_PlayAnimMontage::IsInMontagePlayPeriod(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	FNeonAIBTService_PlayAnimMontageMemory* MyNodeMemory = CastInstanceNodeMemory<FNeonAIBTService_PlayAnimMontageMemory>(NodeMemory);
	if (MyNodeMemory)
	{
		if (MyNodeMemory->SelectedMontageIndex >= 0 && MyNodeMemory->SelectedMontageIndex < Montages.Num())
		{
			float CurrentTimeStamp = OwnerComp.GetWorld()->TimeSeconds;
			constexpr float TimeOffset = 0.055f;
			return CurrentTimeStamp < MyNodeMemory->ExpectedAnimEndTime - TimeOffset;
		}
	}
	return false;
}

bool UNeonAIBTService_PlayAnimMontage::CanPlayAnimMontage_Implementation(UBehaviorTreeComponent* OwnerComp,
	const FNeonAIBTService_PlayAnimMontageMemory& MemoryStruct) const
{
	return true;
}

