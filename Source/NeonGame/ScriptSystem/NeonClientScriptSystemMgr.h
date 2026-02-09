#pragma once

#include "CoreMinimal.h"
#include "ScriptSystemMgrBase.h"
#include "CppCallAsFunc/ClientCppCallAs.h"
#include "NeonSystems/Neon3DModelShow/Neon3DModelShowSubSystem.h"
#include "NeonClientScriptSystemMgr.generated.h"

class UNeonOnlineSubsystem;
class UNeonGSDKSubsystem;
class UNeonLoginSubsystem;
class UPbHelperSubsystem;
class FViewport;

/**
 * Neon项目，管理所有客户端上的ScriptSystem的管理器类。
 */
UCLASS(Abstract, Transient, BlueprintType, NotPlaceable)
class NEONGAME_API UNeonClientScriptSystemMgr : public UScriptSystemMgrBase
{
	GENERATED_BODY()
public:
	UNeonClientScriptSystemMgr(const FObjectInitializer& Initializer);
	static UNeonClientScriptSystemMgr* Get(const UObject* WorldContextObject);
	virtual bool IsClientSystemMgr() const override;
	virtual void Tick(float DeltaTimeSec) override;
	virtual void NativeOnGameInstanceInit() override;
	virtual void NativeOnStartScriptSystemMgr() override;
	virtual void NativeOnShutdownScriptSystemMgr() override;
	virtual void NativeOnRegisterScriptSystem(UScriptSystemBase* ScriptSys) override;
	virtual void NativeOnUnregisterScriptSystem(UScriptSystemBase* ScriptSys) override;

private:
	void _OnGameViewportClose(FViewport* InViewport);
	void _OnPrePIEEnded(const bool bIsSimulation);
	
public:
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	UClientCppCallAs* GetCppCallAsProxy() const { return CppCallAsProxy; }
	
private:
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadWrite, meta=(AllowPrivateAccess=true))
	TObjectPtr<UClientCppCallAs> CppCallAsProxy = nullptr;

public:
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	UNeonOnlineSubsystem* GetNativeOnlineSubSys() const { return NativeOnlineSubSys; };
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	UNeonLoginSubsystem* GetNativeLoginSubSys() const { return NativeLoginSys; }
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	UPbHelperSubsystem* GetNativePbHelperSys() const { return NativePbHelperSys; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UNeonOnlineSubsystem> NativeOnlineSubSys = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UNeonLoginSubsystem> NativeLoginSys = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UPbHelperSubsystem> NativePbHelperSys = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UNeon3DModelShowSubSystem> Native3DModelShowSys = nullptr;

private:
	void DumpMemoryInfo();
	void DumpMemoryInfoTick(float DeltaTimeSec);

	// 1 s 检查
	float StreamingPoolCheckTimeGap = 1.0;
	float StreamingPoolCheckCurrent = 0;

	// 1分钟Dump一次
	float StreamingPoolCheckDumpTimeGap = 60.0;
	float StreamingPoolCheckDumpCurrent = 60.0;

	bool bEnableMemoryInfoTick = false;
};
