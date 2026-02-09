#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "HttpRequestHandler.h"
#include "HttpRouteHandle.h"
#include "HttpServerEditorSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogEditorHTTP, Log, All);

// Forward declaration for HTTP router
class IHttpRouter;

UCLASS()
class UHttpServerEditorSubsystem : public UEditorSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

protected:
    bool bStartHttpServer = false;

    bool OnHttpRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);

private:
    TSharedPtr<IHttpRouter> HttpRouter;
    FHttpRouteHandle RouteHandle;
    uint32 ListenPort = 16888;

};