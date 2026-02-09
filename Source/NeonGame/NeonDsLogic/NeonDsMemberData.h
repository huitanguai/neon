// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "HAL/Platform.h"
struct NeonDsMemberData
{
public:
	int64  PlayerUUID;
	double PreLoginTime;
	double LoginTime;
	double LoginOutTime;
	double DisconnectTime;
	bool bIsKicked;
	double KickTime;
};