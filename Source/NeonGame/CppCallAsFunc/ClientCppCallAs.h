// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CppCallAsFunc/CppCallAsBase.h"
#include "ClientCppCallAs.generated.h"

/**
 * c++调用as接口。
 * 用法：在c++中声明函数，在as中override函数。
 * 注意：在ClientScriptMgrSystem(GameInstanceSubSystem类型）的Initialize()执行后 ，此对象就会被创建，里面的函数就能被调用到。
 */
UCLASS(Abstract, Transient, BlueprintType, NotPlaceable)
class NEONGAME_API UClientCppCallAs : public UCppCallAsBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintImplementableEvent)
	void ZYTestInClient();
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnRepTaskLineIDFromServer(int32 TaskLineID);
	
	UFUNCTION(BlueprintImplementableEvent)
	void ShowReconnectTips(float DuringTimeSec);
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnRepPlayerSkillDataFromServer();
	
	
};
