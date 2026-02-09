// Copyright Epic Games, Inc. All Rights Reserved.

#include "PbHelperSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "ScriptSystem/NeonDsScriptSystemMgr.h"


UPbHelperSubsystem* UPbHelperSubsystem::Get(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject)) return nullptr;
	
	UGameInstance *GameInst = UGameplayStatics::GetGameInstance(WorldContextObject);
	if (!IsValid(GameInst) || GameInst->GetWorldContext() == nullptr) return nullptr;
	
	if (GameInst->IsDedicatedServerInstance())
	{
		if (UNeonDsScriptSystemMgr * DsScriptSysMgr = UNeonDsScriptSystemMgr::Get(GameInst))
		{
			return DsScriptSysMgr->GetNativePbHelperSys();
		}
	}
	else if (UNeonClientScriptSystemMgr *ClientScriptSystemMgr = UNeonClientScriptSystemMgr::Get(GameInst))
	{
		return ClientScriptSystemMgr->GetNativePbHelperSys();
	}
	
	return nullptr;
}
