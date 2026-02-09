#include "NeonHttpGameSystem.h"
#include "Engine.h"
#include "Engine/GameInstance.h"

void UNeonHttpGameSystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 初始化HTTP模块
    HttpModule = &FHttpModule::Get();
}

void UNeonHttpGameSystem::Deinitialize()
{
    Super::Deinitialize();

    // 清理HTTP模块引用
    HttpModule = nullptr;
}

bool UNeonHttpGameSystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// ds上不需要。
	if (CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance())
	{
		return false;
	}

	return true;
}

void UNeonHttpGameSystem::SendGetRequest(const FString& Url)
{
    if (!HttpModule)
    {
        UE_LOG(LogTemp, Error, TEXT("HTTP模块未初始化"));
        return;
    }

    // 创建HTTP请求
    TSharedRef<IHttpRequest> Request = HttpModule->CreateRequest();
    Request->SetURL(Url);
    Request->SetVerb("GET");
    Request->SetHeader("Content-Type", "application/json");

    // 绑定请求完成回调
    Request->OnProcessRequestComplete().BindUObject(this, &UNeonHttpGameSystem::OnRequestCompleted);

    // 发送请求
    if (!Request->ProcessRequest())
    {
        UE_LOG(LogTemp, Error, TEXT("请求发送失败: %s"), *Url);

        this->OnHttpResponseGameReceived(false, TEXT("请求发送失败"), 0);
    }
}

void UNeonHttpGameSystem::OnRequestCompleted(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{

    FString ResponseString = TEXT("");
    int32 StatusCode = 0;

    if (bWasSuccessful && Response.IsValid())
    {
        ResponseString = Response->GetContentAsString();
        StatusCode = Response->GetResponseCode();
    }

    // 将结果传递给AngleScript
    this->OnHttpResponseGameReceived(bWasSuccessful, ResponseString, StatusCode);
}
