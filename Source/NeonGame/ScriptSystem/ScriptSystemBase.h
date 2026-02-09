#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "ScriptSystem/ScriptSystemDefine.h"
#include "ScriptSystemBase.generated.h"

class UScriptSystemMgrBase;

// 脚本层用到的system的基类
UCLASS(Abstract, NotPlaceable)
class UScriptSystemBase : public UObject
{
	GENERATED_BODY()

public:
	UScriptSystemBase(const FObjectInitializer& ObjectInitializer);
protected:
	// 让C++子类可以被调用到。
	virtual void OnNativeInited() {};
	virtual void OnNativeAllScriptSystemFinishInit() {};
	virtual void OnNativeTick(float DeltaTimeSec) {};
	virtual void NativeOnPreWorldBeginPlay(UWorld* CurWorld) {};
	virtual void NativeOnPostWorldEndPlay(UWorld* PendingRemoveWorld) {};
	virtual void OnNativeDestroy() {};

	//当前子系统的Init回调
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPostInit();

	// 所有的ScriptSystem的PostInit完成后的回调，注意：调用顺序和system的申明顺序相同。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnAllScriptSysteFinishInit();
	
	// 执行时机：WorldInitialnizedActors -> OnWorldPreBeginPlay -> Actor:BeginPlay -> World:BeginPlay
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPreWorldBeginPlay(UWorld* CurWorld);

	// 注意：回调此处时，场景中的全部的Actor已经执行完EndPlay了。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPostWorldEndPlay(UWorld* PendingRemoveWorld);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnTick(float DeltaTimeSec);
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPreDestroy();
	
	UPROPERTY(Transient)
	TObjectPtr<UScriptSystemMgrBase> _OwnerMgrSys = nullptr;
	
public:
	bool IsDestroyed() const;
	bool IsTickable() const;
	FName GetSystemName() const { return SystemName; };
	EScriptSysType GetSystemType() const { return eSysType; }
	bool IsRunningInClientNotDs() const { return bIsClientSys; }
	
	UFUNCTION(BlueprintCallable)
	FString ToString() const;

	// 设置是否启用tick。注意：ScriptSystem默认没有启动tick。
	UFUNCTION(BlueprintCallable)
	void SetEnableTick(bool bEnable);

	UScriptSystemMgrBase* GetScritSystemMgr() const;

	UFUNCTION(BlueprintCallable)
	UGameInstance *GetGameInstance() const;
protected:
	// 系统逻辑名称。
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	FName SystemName;
	
	// 纪录一下sys的类型，注意：没有c++类的script system此值可以保持为None。
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	EScriptSysType eSysType = EScriptSysType::eNone;

	// 系统Log名称，调试用。"{SystemName}@{Index}"
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	FString SystemLogTag;

	// 当前ScriptSystem是否已经销毁。
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bIsDestroyed = false;

	// 当前是否可以执行tick函数。默认为false，需要手动开启。
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bIsTickable = false;

	// 当前Sys是否是一个客户端上的ScriptSystem。 false代表是一个DedicatedServer上的ScriptSystem.
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bIsClientSys;
	
	


#pragma region 交叉接口
private:
	friend class UScriptSystemMgrBase;
	
	void _RequestInit(UScriptSystemMgrBase *OwnerMgr, const FName &InSystemTag, const EScriptSysType eType, int32 SeqIndex, bool InIsClientSys);
	void _OnAllScriptSysInit();
	void _OnTick(float DeltaTimeSec);
	void _RequestDestroy();
#pragma endregion


};
