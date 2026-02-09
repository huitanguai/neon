// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SInternalAccountLoginMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SInternalAccountLoginMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SInternalAccountLoginMsgObject();
    virtual ~UC2SInternalAccountLoginMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SInternalAccountLoginMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SInternalAccountLoginMsg; }
	
	// UserName start

	UFUNCTION(BlueprintCallable)
	FString GetUserName() const;

	UFUNCTION(BlueprintCallable)
	void SetUserName(const FString& Value);

	// UserName end

private:
    PBMsg::C2SInternalAccountLoginMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
