// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameServerCheatSubsystem.h"
#include "ProtobufMesg/ProtoWrapper/Login/C2SServerCheatMsgObject.h"
#include "Engine/Engine.h"
#include "Engine/Console.h"

DEFINE_LOG_CATEGORY(LogGSCheat);

//TAutoConsoleVariable<FString> CVarAddCoin(
//	TEXT("GameServerCheat.AddCoin"),
//	TEXT("100"),
//	TEXT("100:添加100货币"),
//	ECVF_Default
//);

void UGameServerCheatSubsystem::OnNativeInited()
{
	Cmd2Comment.Empty();
	InitCmd2Comment();
	
	IConsoleManager::Get().RegisterConsoleCommand(
		*FString::Printf(TEXT("GameServerCheat")), // 生成命令字符串
		TEXT("Command <Arg1> <Arg2>..."),
		FConsoleCommandWithArgsDelegate::CreateLambda([this](TArray<FString> Args)
			{
				if (Args.Num() > 0)
				{
					FString Command = Args[0];
					Args.RemoveAt(0);
					this->GameServerCheat(Command, Args); // 调用 GameServerCheat 并传入 Cmd 和 Args
				}

			}),
		ECVF_Default
	);

	for (const auto& Cmd : Cmd2Comment)
	{
		IConsoleManager::Get().RegisterConsoleCommand(
			*FString::Printf(TEXT("GameServerCheat.%s"), *Cmd.Key), // 生成命令字符串
			*Cmd.Value,
			FConsoleCommandWithArgsDelegate::CreateLambda([this, Cmd](const TArray<FString>& Args)
				{
					this->GameServerCheat(Cmd.Key, Args); // 调用 GameServerCheat 并传入 Cmd 和 Args
				}),
			ECVF_Default
		);
	}
	
}

