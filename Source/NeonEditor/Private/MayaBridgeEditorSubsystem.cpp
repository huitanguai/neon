#include "MayaBridgeEditorSubsystem.h"

#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Networking.h"
#include "Async/Async.h"
#include "Misc/ScopeExit.h"
#include "Json.h"
#include "JsonUtilities.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Containers/Ticker.h"  // FTSTicker / FTicker
#include "Containers/Ticker.h"   // FTSTicker/FTickerDelegate
#include "IPythonScriptPlugin.h"
#include "PythonScriptTypes.h"
#include "HAL/Event.h"

// ---------- 工具：在 Game Thread 执行一个函数 ----------
// - 若当前就是 GT：直接执行
// - 若是其它线程：派发到 GT，并用 FEvent 阻塞等待
static void RunOnGameThreadBlocking(TFunction<void()> Fn)
{
	if (IsInGameThread())
	{
		Fn();
		return;
	}

	FEvent* Done = FPlatformProcess::GetSynchEventFromPool(false); // auto-reset

	// UE5: 用 FTSTicker 把任务排到主线程（非 TaskGraph），执行一次后移除
	FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([Done, Fn = MoveTemp(Fn)](float /*DeltaTime*/)
		{
			Fn();                // 在主线程执行
			Done->Trigger();     // 通知工作线程
			return false;        // 只执行一次
		}),
		0.0f                      // 0 秒延迟，下一帧执行
	);

	ensureMsgf(!IsInGameThread(), TEXT("RunOnGameThreadBlocking: should not block on the Game Thread"));
	Done->Wait();  // 阻塞当前(非GT)线程，直到主线程执行完成
	FPlatformProcess::ReturnSynchEventToPool(Done);
}

// ---------- 处理 exec_python / exec_python_file（自由函数，避免在 .h 暴露 Json 类型） ----------
static bool HandleExecPythonJSON(const TSharedPtr<FJsonObject>& Obj, TSharedRef<FJsonObject> Out)
{
	if (!Obj.IsValid()) return false;

	FString Cmd;
	if (!Obj->TryGetStringField(TEXT("cmd"), Cmd)) return false;

	if (Cmd == TEXT("exec_python_file"))
	{
		FString Path; bool bOk = false; FString Err;
		if (!Obj->TryGetStringField(TEXT("path"), Path) || Path.IsEmpty())
		{
			Out->SetBoolField(TEXT("ok"), false);
			Out->SetStringField(TEXT("error"), TEXT("missing_path"));
			return true;
		}

		RunOnGameThreadBlocking([&]()
		{
			if (IPythonScriptPlugin::Get())
			{
				FPythonCommandEx Py;
				Py.Command = Path;
				Py.ExecutionMode = EPythonCommandExecutionMode::ExecuteFile;
				Py.FileExecutionScope = EPythonFileExecutionScope::Public;
				bOk = IPythonScriptPlugin::Get()->ExecPythonCommandEx(Py);
			}
			else
			{
				Err = TEXT("PythonScriptPlugin not loaded/enabled");
			}
		});

		Out->SetBoolField(TEXT("ok"), bOk);
		if (!bOk && !Err.IsEmpty())
			Out->SetStringField(TEXT("error"), Err);
		return true;
	}
	else if (Cmd == TEXT("exec_python"))
	{
		FString Code; bool bOk = false; FString Err;
		if (!Obj->TryGetStringField(TEXT("code"), Code) || Code.IsEmpty())
		{
			Out->SetBoolField(TEXT("ok"), false);
			Out->SetStringField(TEXT("error"), TEXT("missing_code"));
			return true;
		}

		RunOnGameThreadBlocking([&]()
		{
			if (IPythonScriptPlugin::Get())
			{
				bOk = IPythonScriptPlugin::Get()->ExecPythonCommand(*Code);
			}
			else
			{
				Err = TEXT("PythonScriptPlugin not loaded/enabled");
			}
		});

		Out->SetBoolField(TEXT("ok"), bOk);
		if (!bOk && !Err.IsEmpty())
			Out->SetStringField(TEXT("error"), Err);
		return true;
	}

	return false; // 非本函数处理的 cmd
}

// ---------- UEditorSubsystem 生命周期 ----------
void UMayaBridgeEditorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// 启动时自动开服务（如需手动启/停，可注释掉）
	StartServer(Port);
}

void UMayaBridgeEditorSubsystem::Deinitialize()
{
	StopServer();
}

bool UMayaBridgeEditorSubsystem::StartServer(int32 InPort)
{
	if (bRunning) return true;

	// 仅用 FTcpListener 完成 bind+listen；绑定 127.0.0.1
	const FIPv4Endpoint Endpoint(FIPv4Address(127, 0, 0, 1), InPort);

	Listener = MakeUnique<FTcpListener>(Endpoint, FTimespan::FromMilliseconds(50), /*bInReusable*/true);
	if (!Listener.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[MayaBridge] Failed to create FTcpListener on %s"), *Endpoint.ToString());
		return false;
	}

	Listener->OnConnectionAccepted().BindUObject(this, &UMayaBridgeEditorSubsystem::OnIncomingConnection);

	bRunning = true;
	Port = InPort;

	UE_LOG(LogTemp, Display, TEXT("[MayaBridge][EditorSubsystem] Listening on %s"), *Endpoint.ToString());
	return true;
}

void UMayaBridgeEditorSubsystem::StopServer()
{
	if (!bRunning) return;

	Listener.Reset();
	bRunning = false;

	UE_LOG(LogTemp, Display, TEXT("[MayaBridge][EditorSubsystem] Stopped"));
}

// ---------- 连接/会话 ----------
bool UMayaBridgeEditorSubsystem::OnIncomingConnection(FSocket* ClientSocket, const FIPv4Endpoint& Endpoint)
{
	UE_LOG(LogTemp, Display, TEXT("[MayaBridge] Client connected: %s"), *Endpoint.ToString());

	// 每个客户端独立线程处理（避免 TaskGraph 重入问题）
	Async(EAsyncExecution::Thread, [ClientSocket]()
	{
		ClientWorker(ClientSocket);
	});

	return true;
}

void UMayaBridgeEditorSubsystem::ClientWorker(FSocket* Client)
{
	// 退出时清理
	ON_SCOPE_EXIT
	{
		if (Client)
		{
			Client->Close();
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Client);
		}
		UE_LOG(LogTemp, Display, TEXT("[MayaBridge] Client disconnected"));
	};

	// 基本 socket 参数
	if (Client)
	{
		int32 NewSize = 0;
		Client->SetNoDelay(true);
		Client->SetNonBlocking(false);
		Client->SetSendBufferSize(256 * 1024, NewSize);
		Client->SetReceiveBufferSize(256 * 1024, NewSize);
	}

	// 欢迎行（必须含 '\n'）
	SendLine(Client, TEXT("{\"hello\":\"ue-editor\",\"version\":1}\n"));

	FString Line;
	while (RecvLine(Client, Line))
	{
		const FString Reply = HandleJsonLine(Line);
		if (!SendLine(Client, Reply + TEXT("\n")))
		{
			break;
		}
	}
}

// ---------- 协议：处理一行 JSON 并返回一行 JSON ----------
FString UMayaBridgeEditorSubsystem::HandleJsonLine(const FString& Line)
{
	// 解析 JSON 入参
	TSharedPtr<FJsonObject> Obj;
	{
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Line);
		FJsonSerializer::Deserialize(Reader, Obj);
	}

	TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();

	if (!Obj.IsValid())
	{
		Out->SetStringField(TEXT("error"), TEXT("invalid_json"));
	}
	else
	{
		// 先处理 exec_python / exec_python_file
		if (::HandleExecPythonJSON(Obj, Out))
		{
			// 已处理
		}
		else
		{
			// 其他命令
			FString Cmd;
			if (!Obj->TryGetStringField(TEXT("cmd"), Cmd))
			{
				Out->SetStringField(TEXT("error"), TEXT("missing_cmd"));
			}
			else if (Cmd == TEXT("ping"))
			{
				Out->SetStringField(TEXT("reply"), TEXT("pong"));
			}
			else if (Cmd == TEXT("echo"))
			{
				if (TSharedPtr<FJsonValue> Data = Obj->TryGetField(TEXT("data")))
				{
					Out->SetField(TEXT("data"), Data);
				}
				else
				{
					Out->SetStringField(TEXT("warning"), TEXT("no_data"));
				}
			}
			else
			{
				Out->SetStringField(TEXT("error"), TEXT("unknown_cmd"));
			}
		}
	}

	// 单行 JSON 输出（Condensed，无换行/缩进）
	FString OutStr;
	TSharedRef< TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>> >
		Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&OutStr);
	FJsonSerializer::Serialize(Out, Writer);
	return OutStr;
}

// ---------- I/O 工具 ----------
bool UMayaBridgeEditorSubsystem::RecvLine(FSocket* Socket, FString& OutLine)
{
	OutLine.Empty();
	if (!Socket) return false;

	TArray<uint8> Buffer;
	Buffer.Reserve(1024);

	uint8 Byte = 0;
	int64 Total = 0;
	while (true)
	{
		int32 Read = 0;
		if (!Socket->Recv(&Byte, 1, Read))
		{
			return false; // 连接关闭或错误
		}
		if (Read <= 0) continue;

		if (Byte == '\n')
		{
			break;
		}

		Buffer.Add(Byte);
		Total++;
		if (Total > 1024 * 1024) // 1MB 安全上限
		{
			return false;
		}
	}

	// UTF-8 -> TCHAR（避免 std::string）
	const char* DataPtr = reinterpret_cast<const char*>(Buffer.GetData());
	int32 DataLen = Buffer.Num();
	FUTF8ToTCHAR Conv(DataPtr, DataLen);
	OutLine = FString(Conv.Length(), Conv.Get());
	OutLine.TrimStartAndEndInline();
	return true;
}

bool UMayaBridgeEditorSubsystem::SendLine(FSocket* Socket, const FString& Line)
{
	if (!Socket) return false;

	FTCHARToUTF8 Conv(*Line);
	const uint8* Data = reinterpret_cast<const uint8*>(Conv.Get());
	int32 TotalBytes = Conv.Length(); // 不含 '\0'
	int32 SentTotal = 0;

	while (SentTotal < TotalBytes)
	{
		int32 SentNow = 0;
		if (!Socket->Send(Data + SentTotal, TotalBytes - SentTotal, SentNow))
		{
			UE_LOG(LogTemp, Warning, TEXT("[MayaBridge] Send failed after %d/%d bytes"), SentTotal, TotalBytes);
			return false;
		}
		if (SentNow <= 0)
		{
			FPlatformProcess::Sleep(0.001f);
			continue;
		}
		SentTotal += SentNow;
	}
	return true;
}

