#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Runtime/Online/HTTP/Public/Http.h"
#include "NeonHttpGameSystem.generated.h"   

// 声明委托：用于将HTTP响应传递给AngleScript
//DECLARE_DELEGATE_ThreeParams(FOnHttpResponseReceived, bool /*bSuccess*/, const FString& /*ResponseString*/, int32 /*StatusCode*/);

UCLASS()
class NEONGAME_API UNeonHttpGameSystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    // 子系统初始化
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    
    // 子系统销毁
    virtual void Deinitialize() override;

    //判断要不要开启
    bool ShouldCreateSubsystem(UObject* Outer) const;

    // 发送GET请求
    UFUNCTION(BlueprintCallable, Category = "Neon|HTTP")
    void SendGetRequest(const FString& Url);

    // 绑定响应回调（供AngleScript使用）
    //void BindResponseCallback();

protected:
	UFUNCTION(BlueprintImplementableEvent)
    void OnInit();

    UFUNCTION(BlueprintImplementableEvent)
	void OnHttpResponseGameReceived(bool bSuccess, const FString& responseString, int32 statusCode);

private:
    // HTTP请求完成回调（C++内部）
    void OnRequestCompleted(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);

    // 存储AngleScript绑定的回调
    //FOnHttpResponseReceived ResponseCallback;

    // HTTP模块引用
    FHttpModule* HttpModule;
};
