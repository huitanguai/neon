// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/trace.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSTraceSettingReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSTraceSettingReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSTraceSettingReqObject();
    virtual ~UCSTraceSettingReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSTraceSettingReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSTraceSettingReq; }
	
	// key start

	UFUNCTION(BlueprintCallable)
	int64 Getkey() const;

	UFUNCTION(BlueprintCallable)
	void Setkey(int64 Value);

	// key end

	// value start

	UFUNCTION(BlueprintCallable)
	int32 Getvalue() const;

	UFUNCTION(BlueprintCallable)
	void Setvalue(int32 Value);

	// value end

private:
    PBMsg::CSTraceSettingReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
