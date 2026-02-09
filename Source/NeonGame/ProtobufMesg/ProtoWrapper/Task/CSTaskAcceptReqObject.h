// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSTaskAcceptReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSTaskAcceptReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSTaskAcceptReqObject();
    virtual ~UCSTaskAcceptReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSTaskAcceptReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSTaskAcceptReq; }
	
	// config_id start

	UFUNCTION(BlueprintCallable)
	int32 Getconfig_id() const;

	UFUNCTION(BlueprintCallable)
	void Setconfig_id(int32 Value);

	// config_id end

private:
    PBMsg::CSTaskAcceptReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
