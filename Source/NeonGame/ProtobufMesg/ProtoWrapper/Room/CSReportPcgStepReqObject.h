// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSReportPcgStepReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSReportPcgStepReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSReportPcgStepReqObject();
    virtual ~UCSReportPcgStepReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSReportPcgStepReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSReportPcgStepReq; }
	
	// Step start

	UFUNCTION(BlueprintCallable)
	int32 GetStep() const;

	UFUNCTION(BlueprintCallable)
	void SetStep(int32 Value);

	// Step end

	// Progress start

	UFUNCTION(BlueprintCallable)
	int32 GetProgress() const;

	UFUNCTION(BlueprintCallable)
	void SetProgress(int32 Value);

	// Progress end

private:
    PBMsg::CSReportPcgStepReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
