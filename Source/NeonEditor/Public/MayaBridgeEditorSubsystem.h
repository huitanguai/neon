// // Fill out your copyright notice in the Description page of Project Settings.
//
// #pragma once
//
// #include "CoreMinimal.h"
// #if WITH_EDITOR
// #include "EditorSubsystem.h"
// #include "Common/TcpListener.h"
// #include "Json.h"
// #include "JsonUtilities.h"
// #include "IPythonScriptPlugin.h"
// #include "PythonScriptTypes.h"
// #include "HAL/Event.h"
// #include "Policies/CondensedJsonPrintPolicy.h"
// #include "MayaBridgeEditorSubsystem.generated.h"
//
// class FSocket;
// class FTcpListener;
// struct FIPv4Endpoint;
// /**
//  * 
//  */
// UCLASS()
// class NEONEDITOR_API UMayaBridgeEditorSubsystem : public UEditorSubsystem
// /**
//  * Editor 内运行的本地 TCP 接口（127.0.0.1:18888）
//  * Maya 通过一行一个 JSON 与其交互：
//  *  - {"cmd":"ping"}        -> {"reply":"pong"}
//  *  - {"cmd":"echo","data":{...}} -> {"data":{...}}
//  */
// {
// 	GENERATED_BODY()
//
// public:
// 	// UEditorSubsystem
// 	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
// 	virtual void Deinitialize() override;
//
// 	// 手动控制（也可在蓝图/Editor Utility Widget 中调用）
// 	UFUNCTION(BlueprintCallable, CallInEditor, Category="MayaBridge")
// 	bool StartServer(int32 InPort = 18888);
//
// 	UFUNCTION(BlueprintCallable, CallInEditor, Category="MayaBridge")
// 	void StopServer();
//
// 	UFUNCTION(BlueprintPure, Category="MayaBridge")
// 	bool IsRunning() const { return bRunning; }
// 	
// 	
// private:
// 	bool bRunning = false;
// 	int32 Port = 18887;
//
// 	TUniquePtr<FTcpListener> Listener;
// 	// FSocket* ListenSocket = nullptr;
//
// 	// 连接回调
// 	bool OnIncomingConnection(FSocket* ClientSocket, const FIPv4Endpoint& Endpoint);
//
// 	// 客户端处理（独立线程）
// 	static void ClientWorker(FSocket* Client);
//
// 	// 协议处理
// 	static FString HandleJsonLine(const FString& Line);
//
// 	// 简易行收发
// 	static bool RecvLine(FSocket* Socket, FString& OutLine);
// 	static bool SendLine(FSocket* Socket, const FString& Line);
//
//
// 	// static bool HandleExecPythonJSON(const TSharedPtr<FJsonObject>& Obj, TSharedRef<FJsonObject> Out);
// };
//
// #endif // WITH_EDITOR


#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"

// 由于下面要在头文件里使用 TUniquePtr<FTcpListener>，必须提供完整类型：
#include "Common/TcpListener.h"     // FTcpListener

#include "MayaBridgeEditorSubsystem.generated.h"

class FSocket;
struct FIPv4Endpoint;

/**
 * 本地 TCP 服务（仅 Editor）：127.0.0.1:Port
 * - 一行一个 JSON（UTF-8、以 '\n' 结尾）
 * - 支持 ping/echo/exec_python/exec_python_file
 */
UCLASS()
class UMayaBridgeEditorSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	// UEditorSubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 可从蓝图/UE Python 手动启停
	UFUNCTION(BlueprintCallable, CallInEditor, Category="MayaBridge")
	bool StartServer(int32 InPort = 18887);

	UFUNCTION(BlueprintCallable, CallInEditor, Category="MayaBridge")
	void StopServer();

	UFUNCTION(BlueprintPure, Category="MayaBridge")
	bool IsRunning() const { return bRunning; }

private:
	// 监听/工作
	bool OnIncomingConnection(FSocket* ClientSocket, const FIPv4Endpoint& Endpoint);
	static void ClientWorker(FSocket* Client);

	// 协议：生成回包（单行 JSON）
	static FString HandleJsonLine(const FString& Line);

	// 工具：读/写一行
	static bool RecvLine(FSocket* Socket, FString& OutLine);
	static bool SendLine(FSocket* Socket, const FString& Line);

private:
	bool bRunning = false;
	int32 Port = 18887;

	TUniquePtr<FTcpListener> Listener;  // 只用 FTcpListener，不再手动建 ListenSocket
};
