// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SReconnectLoginMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SReconnectLoginMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SReconnectLoginMsgObject();
    virtual ~UC2SReconnectLoginMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SReconnectLoginMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SReconnectLoginMsg; }
	
	// PlayerUUID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUUID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerUUID(int64 Value);

	// PlayerUUID end

	// InnerToken start

	UFUNCTION(BlueprintCallable)
	FString GetInnerToken() const;

	UFUNCTION(BlueprintCallable)
	void SetInnerToken(const FString& Value);

	// InnerToken end

private:
    PBMsg::C2SReconnectLoginMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
