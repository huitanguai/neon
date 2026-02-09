// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ScriptSystemMgrBase.h"
#include "CppCallAsFunc/DsCppCallAs.h"
#include "NeonDsScriptSystemMgr.generated.h"

class UNeonDsLogicSubsystem;
class UNeonInteractDeviceSubsystem;
class UPbHelperSubsystem;

/**
 * Neon项目，管理DedicatedServer上的所有的ScriptSystem。
 */
UCLASS(Abstract, Transient, BlueprintType, NotPlaceable)
class NEONGAME_API UNeonDsScriptSystemMgr : public UScriptSystemMgrBase
{
	GENERATED_BODY()
public:
	UNeonDsScriptSystemMgr(const FObjectInitializer& Initializer);
	
	static UNeonDsScriptSystemMgr* Get(const UObject* WorldContextObject);
	virtual bool IsClientSystemMgr() const override;
	virtual void Tick(float DeltaTime) override;
	virtual void NativeOnGameInstanceInit() override;
	virtual void NativeOnStartScriptSystemMgr() override;
	virtual void NativeOnShutdownScriptSystemMgr() override;
	virtual void NativeOnRegisterScriptSystem(UScriptSystemBase* ScriptSys) override;
	virtual void NativeOnUnregisterScriptSystem(UScriptSystemBase* ScriptSys) override;

private:
	void _OnPrePIEEnded(const bool bIsSimulation);
	
public:
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	UDsCppCallAs* GetCppCallAsProxy() const { return CppCallAsProxy; }
	
private:
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadWrite, meta=(AllowPrivateAccess=true))
	TObjectPtr<UDsCppCallAs> CppCallAsProxy = nullptr;

public:
	UNeonDsLogicSubsystem * GetNativeNeonDsLogicSys() const { return NativeDsLogicsys;}
	UNeonInteractDeviceSubsystem * GetNativeInteractDeviceSys() const { return NativeInteractDevicesys; }
	UPbHelperSubsystem* GetNativePbHelperSys() const { return NativePbHelperSys;}
	
private:
	UPROPERTY(Transient)
	TObjectPtr<UNeonDsLogicSubsystem> NativeDsLogicsys = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNeonInteractDeviceSubsystem> NativeInteractDevicesys = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UPbHelperSubsystem> NativePbHelperSys = nullptr;
};
