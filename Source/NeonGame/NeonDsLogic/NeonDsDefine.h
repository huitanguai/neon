// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"
#include "NeonDsDefine.generated.h"

//房间成员的场景状态(在局外服务器维护)
UENUM(Blueprintable)
enum class EMemberEnterStatus :uint8
{
	EMemberEnterStatus_NotEnter = 0,	//未进入DS
	EMemberEnterStatus_Entered  = 1,	//已经进入DS
	EMemberEnterStatus_WeakNet	= 2,	//弱网
	EMemberEnterStatus_Offline	= 3,	//中途离线
	EMemberEnterStatus_Abandon	= 4,	//主动放弃对局
};

UENUM(Blueprintable)
enum class EQuitMatchReason:uint8
{
	QMR_None = 0,
	QMR_Abandon,	//主动放弃
	QMR_Offline,	//掉线 
	QMR_Kicked,		//被踢
	QMR_GmKicked,	//被GM踢
};

UENUM()
enum class ELoginDsResult :uint8
{
	LDSR_Succeed = 0,		//成功
	LDSR_UniqueIdInvalid,	//UniqueId不合法
	LDSR_NotDsRoomMember,	//不是DS所属的房间成员
	LDSR_AlreadyDropOut,	//已经退出对局了
	LDSR_PlayerControllerNotFound,
	LDSR_LoginDSTooLate,	//登陆DS太晚了
};