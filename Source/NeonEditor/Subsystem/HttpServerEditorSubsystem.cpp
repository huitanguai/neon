#include "HttpServerEditorSubsystem.h"
#include "HttpServerModule.h"
#include "IHttpRouter.h"
#include "HttpServerResponse.h"
#include "HttpResultCallback.h"
#include "HttpPath.h"
#include "IPAddress.h"

#include "Utilities/PCGMapGeneratorContext.h"

DEFINE_LOG_CATEGORY(LogEditorHTTP);


void UHttpServerEditorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 获取完整的命令行字符串，例如："UE4Editor.exe MyProject.uproject -StartHttpServer"
    FString FullCmdLine = FCommandLine::Get();

    bStartHttpServer = FParse::Param(FCommandLine::Get(), TEXT("StartHttpServer"));
    if (!bStartHttpServer)
    {
        return;
    }

    UE_LOG(LogEditorHTTP, Log, TEXT("HttpServerEditorSubsystem initializing"));

    FHttpServerModule::Get();
    if (!FHttpServerModule::IsAvailable())
    {
        UE_LOG(LogEditorHTTP, Warning, TEXT("HttpServerModule not available"));
        return;
    }

    // Acquire router for the desired port
    HttpRouter = FHttpServerModule::Get().GetHttpRouter(ListenPort);
    if (!HttpRouter.IsValid())
    {
        UE_LOG(LogEditorHTTP, Error, TEXT("Failed to obtain HttpRouter for port %d"), ListenPort);
        return;
    }

    FHttpRequestHandler Handler = FHttpRequestHandler::CreateUObject(this, &UHttpServerEditorSubsystem::OnHttpRequest);

    // Bind a simple route at /editor that responds to GET and POST
    FHttpPath Path(TEXT("/PCGGenerator"));
    RouteHandle = HttpRouter->BindRoute(Path, EHttpServerRequestVerbs::VERB_GET | EHttpServerRequestVerbs::VERB_POST, Handler);
    if (!RouteHandle.IsValid())
    {
        UE_LOG(LogEditorHTTP, Error, TEXT("Failed to bind /PCGGenerator route"));
    }
    else
    {
        UE_LOG(LogEditorHTTP, Log, TEXT("Bound /PCGGenerator route on port %d"), ListenPort);
        // Ensure listeners are started
        FHttpServerModule::Get().StartAllListeners();
        UE_LOG(LogEditorHTTP, Log, TEXT("Started HTTP PCGGenerator listeners"));
    }
}

bool UHttpServerEditorSubsystem::OnHttpRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
{
    FString Method = TEXT("UNKNOWN");
    switch (Request.Verb)
    {
    case EHttpServerRequestVerbs::VERB_GET: Method = TEXT("GET"); break;
    case EHttpServerRequestVerbs::VERB_POST: Method = TEXT("POST"); break;
    case EHttpServerRequestVerbs::VERB_PUT: Method = TEXT("PUT"); break;
    case EHttpServerRequestVerbs::VERB_DELETE: Method = TEXT("DELETE"); break;
    case EHttpServerRequestVerbs::VERB_PATCH: Method = TEXT("PATCH"); break;
    case EHttpServerRequestVerbs::VERB_OPTIONS: Method = TEXT("OPTIONS"); break;
    default: break;
    }

    FString Peer = TEXT("unknown");
    if (Request.PeerAddress.IsValid())
    {
        Peer = Request.PeerAddress->ToString(true);
    }
    UE_LOG(LogEditorHTTP, Log, TEXT("Received HTTP %s to /PCGGenerator from %s"), *Method, *Peer);

    // Example: if POST, echo back body size
    FString ResponseText = TEXT("TEsttest");

    TUniquePtr<FHttpServerResponse> Response;
    EHttpServerResponseCodes ResponseCode = EHttpServerResponseCodes::Ok;
    if (const FString* exec = Request.QueryParams.Find("exec"))
    {
        if(exec->Equals(TEXT("state"), ESearchCase::IgnoreCase))
        {
            bool bLocalLogState = false;
            if (const FString* LogState = Request.QueryParams.Find("logstate"))
            {
                TTypeFromString<bool>::FromString(bLocalLogState, **LogState);
            }
            FString OutLog;
            int32 GeneratedResultCode = UPCGMapGeneratorContextV3::GetGeneratedResultCode(OutLog, bLocalLogState);
            switch (GeneratedResultCode)
            {
            case -1:
            {
                ResponseText = FString::Printf(TEXT("Failure UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(). Received %d bytes"), Request.Body.Num());
                break;
            }
            case 0:
            {
                if (UPCGMapGeneratorContextV3::IsGenerating())
                {
                    ResponseText = FString::Printf(TEXT("Running UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(). Received %d bytes"), Request.Body.Num());
                }
                else
                {
                    ResponseText = FString::Printf(TEXT("Idle UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(). Received %d bytes"), Request.Body.Num());
                }
                break;
            }
            case 1:
            {
                ResponseText = FString::Printf(TEXT("Success UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(). Received %d bytes"), Request.Body.Num());
                break;
            }
            }
            ResponseText = ResponseText + TEXT("\nLog Output:\r\n") + OutLog;
            ResponseCode = EHttpServerResponseCodes::Ok;
        }
        else if (exec->Equals(TEXT("generate"), ESearchCase::IgnoreCase))
        {
            FString NewDataTime = "20251125";
            int32 NewSeed = -1;
            int32 NewPOISeed = -1;
            FString NewID = "";
			bool bLocalBuildPaths = false;
            if (const FString* Seed = Request.QueryParams.Find("seed"))
            {
                TTypeFromString<int32>::FromString(NewSeed, **Seed);
            }    
            if (const FString* POISeed = Request.QueryParams.Find("poiseed"))
            {
                TTypeFromString<int32>::FromString(NewPOISeed, **POISeed);
            }
            if (const FString* DataTime = Request.QueryParams.Find("datatime"))
            {
                NewDataTime = *DataTime;
            }
            if (const FString* ID = Request.QueryParams.Find("mapid"))
            {
                NewID = *ID;
            }
            if (const FString* BuildPath = Request.QueryParams.Find("buildpath"))
            {
                 TTypeFromString<bool>::FromString(bLocalBuildPaths, **BuildPath);
            }
            if (UPCGMapGeneratorContextV3::IsGenerating())
            {
                ResponseText = FString::Printf(TEXT("Running UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(). Received %d bytes"), Request.Body.Num());
                ResponseCode = EHttpServerResponseCodes::Ok;
            }
            else
            {
                ResponseText = FString::Printf(TEXT("Start UPCGMapGeneratorContextV3::GeneratePCGMapFromAll() Now. Received %d bytes"), Request.Body.Num());
                ResponseCode = EHttpServerResponseCodes::Ok;
                UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(NewDataTime, NewSeed, NewPOISeed, NewID, bLocalBuildPaths);
            }
        }
        else
        {
            ResponseText = TEXT("Not implement Exception");
            ResponseCode = EHttpServerResponseCodes::Ok;
        }
    }
    else
    {
        ResponseCode = EHttpServerResponseCodes::Ok;
    }

    Response = FHttpServerResponse::Create(ResponseText, TEXT("text/plain"));
    Response->Code = ResponseCode;

    OnComplete(MoveTemp(Response));
    return true; // we handled it and will call OnComplete
}


void UHttpServerEditorSubsystem::Deinitialize()
{
    Super::Deinitialize();

    if (!bStartHttpServer)
    {
        return;
    }

    UE_LOG(LogEditorHTTP, Log, TEXT("HttpServerEditorSubsystem deinitializing"));

    if (HttpRouter.IsValid() && RouteHandle.IsValid())
    {
        HttpRouter->UnbindRoute(RouteHandle);
        UE_LOG(LogEditorHTTP, Log, TEXT("Unbound /PCGGenerator route"));
    }

    // Stop listeners if desired
    FHttpServerModule::Get().StopAllListeners();
    UE_LOG(LogEditorHTTP, Log, TEXT("Stopped HTTP listeners"));

    HttpRouter.Reset();
    RouteHandle.Reset();
}