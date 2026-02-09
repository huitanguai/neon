

#include "NeonGameInstSubsystemBase.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "UObject/Class.h"
#include "Engine/StreamableManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

#include "Kismet/GameplayStatics.h"

UNeonGameInstSubsystemBase::UNeonGameInstSubsystemBase(const FObjectInitializer& Initializer):Super(), FTickableGameObject(IsTemplate() ? ETickableTickType::Never : ETickableTickType::NewObject)
{
	
}

bool UNeonGameInstSubsystemBase::NativeShouldCreateSystem(UObject* Outer) const 
{ 
	UE_LOG(LogTemp, Error, TEXT("GameInstanceSubSystem子类:%s 必须override function:'NativeShouldCreateSystem()', 否则此SubSystem不会创建创建！"), *(GetClass()->GetName()));
	UE_LOG(LogTemp, Error, TEXT("GameInstanceSubSystem子类:%s 必须override function:'NativeShouldCreateSystem()', 否则此SubSystem不会创建创建！"), *(GetClass()->GetName()));
	UE_LOG(LogTemp, Error, TEXT("GameInstanceSubSystem子类:%s 必须override function:'NativeShouldCreateSystem()', 否则此SubSystem不会创建创建！"), *(GetClass()->GetName()));
	return false; 
} // 子类需要重载此函数。

void UNeonGameInstSubsystemBase::HandleOnPreWorldBeginPlayEvent(UWorld *CurWorld)
{
	if (!IsUnreachable() && _bInitialized)
	{
		NativeOnPreWorldBeginPlay(CurWorld);
		BP_OnPreWorldBeginPlay(CurWorld);
	}
}

void UNeonGameInstSubsystemBase::HandleOnPostWorldEndPlayEvent(UWorld* PendingRemoveWorld)
{
	if (!IsUnreachable() && _bInitialized)
	{
		NativeOnPostWorldEndPlay(PendingRemoveWorld);
		BP_OnPostWorldEndPlay(PendingRemoveWorld);
	}
}

void UNeonGameInstSubsystemBase::HandleOnScriptSystemMgrStartEvent(UWorld* StartFromWorld)
{
	if (!IsUnreachable() && _bInitialized)
	{
		NativeOnScriptSystemMgrStart(StartFromWorld);
		BP_OnSystemStart(StartFromWorld);
	}
}

void UNeonGameInstSubsystemBase::HandleOnScriptSystemMgrShutdownEvent()
{
	if (!IsUnreachable() && _bInitialized)
	{
		NativeOnScriptSystemMgrShutdown();
		BP_OnSystemShutdown();
	}
}
