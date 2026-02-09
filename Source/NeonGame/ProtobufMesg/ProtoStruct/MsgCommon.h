#pragma once

#include "MsgCommon.generated.h"

// 角色信息。账号下面的角色信息。
USTRUCT(BlueprintType)
struct FAccountRoleInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	int64 PlayerUUID = 0;

	UPROPERTY(BlueprintReadWrite)
	FString PlayerName;
};

//房间信息
USTRUCT(BlueprintType)
struct FRoomInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	int64	RoomId = 0;	//房间号
	
	UPROPERTY(BlueprintReadWrite)
	FString	RoomName;	//房间名字

	UPROPERTY(BlueprintReadWrite)
	int32	Difficulty = 0;	//难度等级
	
	UPROPERTY(BlueprintReadWrite)
	int32   Status = 0;	//房间状态，1:等待中,未满员; 2:已开始，可加入; 3:等待中，已满员; 4:已开始，已满员
	
	UPROPERTY(BlueprintReadWrite)
	int32   CurMembers = 0;	//当前加入房间人数
	
	UPROPERTY(BlueprintReadWrite)
	int32   MaxMembers = 0;	//最大加入房间人数
	
	UPROPERTY(BlueprintReadWrite)
	int32   MapId = 0;		//地图标识

	UPROPERTY(BlueprintReadWrite)
	FString	Password;	//房间密码，可以为空
	
	UPROPERTY(BlueprintReadWrite)
	int64   OwnerPlayerId = 0;	//房主的玩家ID
};

//房间成员信息
USTRUCT(BlueprintType)
struct FRoomMemberInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	FAccountRoleInfo RoleInfo;	//通用角色信息

	UPROPERTY(BlueprintReadWrite)
	int32 ReadyStatus = 0;		//房间准备的状态，0:未准备; 1:装备中; 2:已准备
	//其他信息
};
