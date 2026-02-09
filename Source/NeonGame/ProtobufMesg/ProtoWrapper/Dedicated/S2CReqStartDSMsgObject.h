// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CReqStartDSMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CReqStartDSMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CReqStartDSMsgObject();
    virtual ~US2CReqStartDSMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CReqStartDSMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CReqStartDSMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// DsCount start

	UFUNCTION(BlueprintCallable)
	int32 GetDsCount() const;

	UFUNCTION(BlueprintCallable)
	void SetDsCount(int32 Value);

	// DsCount end

private:
    PBMsg::S2CReqStartDSMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
