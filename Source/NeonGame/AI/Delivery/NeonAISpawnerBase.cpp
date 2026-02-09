#include "NeonAISpawnerBase.h"

#include "Containers/Ticker.h"

TStatId UNeonAISpawnerSubsystemBase::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAISpawnerSubsystemBase, STATGROUP_Tickables);
}

bool UNeonAISpawnerSubsystemBase::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return false;
}

void UNeonAISpawnerBase::Initialize(UNeonAISpawnerSubsystemBase* SpawnerSubsystem)
{
	CachedSpawnerSubsystem = SpawnerSubsystem;
	BP_Initialize(SpawnerSubsystem);
}

void UNeonAISpawnerBase::Reset()
{
	BP_Reset();
	CachedSpawnerSubsystem = nullptr;
}

void UNeonAISpawnerBase::Tick(const float DeltaTime)
{
	if (IsActive())
	{
		if (ShouldGenerateLocation())
		{
			GenerateLocation_Sync(DeltaTime);
		}
		GenerateLocationFrame++;
		if (ShouldProcessSpawning())
		{
			ProcessSpawning(DeltaTime);
		}
		// 放到最后有一点好处，一般使用BP_Tick作启停控制的话，可以确保生成相关逻辑执行时数据都是有效的
		BP_Tick(DeltaTime);
	}
}

bool UNeonAISpawnerBase::ShouldGenerateLocation_Implementation() const
{
	return true;
}

bool UNeonAISpawnerBase::ShouldProcessSpawning_Implementation() const
{
	return true;
}

bool UNeonAISpawnerBase::IsActive_Implementation() const
{
	return bActive && IsValid(CachedSpawnerSubsystem);
}

#if WITH_EDITOR

void UNeonAISpawnerBase::PostLoad()
{
	Super::PostLoad();
	TWeakObjectPtr<UNeonAISpawnerBase> WeakThis(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis](float)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->BP_OnPostLoad();
		}
		return false;
	}));
}

void UNeonAISpawnerBase::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	K2_OnPostEditChangeProperty(PropertyChangedEvent.GetPropertyName(), PropertyChangedEvent.GetMemberPropertyName());
}

#endif
