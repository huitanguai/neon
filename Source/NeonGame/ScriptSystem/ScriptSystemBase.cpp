#include "ScriptSystemBase.h"
#include "ScriptSystem/ScriptSystemMgrBase.h"


#define LOCTEXT_NAMESPACE "ScriptSystem"

UScriptSystemBase::UScriptSystemBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool UScriptSystemBase::IsDestroyed() const
{
	return bIsDestroyed;
}

bool UScriptSystemBase::IsTickable() const
{
	return bIsTickable && !bIsDestroyed;
}

UScriptSystemMgrBase* UScriptSystemBase::GetScritSystemMgr() const
{
	return _OwnerMgrSys;
}

UGameInstance* UScriptSystemBase::GetGameInstance() const
{
	if (_OwnerMgrSys != nullptr)
	{
		return _OwnerMgrSys->GetGameInstance();
	}
	return nullptr;
}

FString UScriptSystemBase::ToString() const
{
	return SystemLogTag;
}

void UScriptSystemBase::SetEnableTick(bool bEnable)
{
	if (bEnable != bIsTickable)
	{
		bIsTickable = bEnable;
		UE_LOG(LogTemp, Log, TEXT("UScriptSystemBase::SetEnableTick, Name:%s, NewTickable:%d"), *SystemLogTag, bIsTickable);
	}
}

void UScriptSystemBase::_RequestInit(UScriptSystemMgrBase *OwnerMgr, const FName &InSystemTag, const EScriptSysType eType, int32 SeqIndex, bool InIsClientSys)
{
	_OwnerMgrSys = OwnerMgr;
	SystemName = FName(InSystemTag);
	eSysType = eType;
	bIsClientSys = InIsClientSys;
	FString IsClientTag = InIsClientSys ? TEXT("C") : TEXT("S");
	SystemLogTag = FString::Format(TEXT("{0}@{1}@{2}"), {InSystemTag.ToString(), IsClientTag, SeqIndex });
	
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemBase::RequestInit, Name:%s, ClasName:%s, Type:%s"), *SystemLogTag, *(GetClass()->GetName()), *UEnum::GetValueAsString(eType));

	OnNativeInited();

	BP_OnPostInit();
}

void UScriptSystemBase::_OnAllScriptSysInit()
{
	OnNativeAllScriptSystemFinishInit();
	
	BP_OnAllScriptSysteFinishInit();
}

void UScriptSystemBase::_OnTick(float DeltaTimeSec)
{
	OnNativeTick(DeltaTimeSec);

	BP_OnTick(DeltaTimeSec);
}

void UScriptSystemBase::_RequestDestroy()
{
	check(!bIsDestroyed); // 重入？？？
	bIsDestroyed = true;

	UE_LOG(LogTemp, Log, TEXT("UScriptSystemBase::RequestDestroy, Name:%s, ClsName:%s"), *SystemLogTag, *(GetClass()->GetName()));

	OnNativeDestroy();

	BP_OnPreDestroy();

	_OwnerMgrSys = nullptr; // release ref
	
	// SystemName和SystemType还有用，需要保留！！！
}



#undef LOCTEXT_NAMESPACE
