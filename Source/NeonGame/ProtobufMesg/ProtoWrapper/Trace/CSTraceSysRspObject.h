// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TraceSettingInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/trace.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSTraceSysRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSTraceSysRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSTraceSysRspObject();
    virtual ~UCSTraceSysRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSTraceSysRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSTraceSysRsp; }
	
	// traces start

	UFUNCTION(BlueprintCallable)
	int32 Sizetraces();

	UFUNCTION(BlueprintCallable)
	bool Emptytraces();

	UFUNCTION(BlueprintCallable)
	UTraceSettingInfoObject* Addtraces();

	UFUNCTION(BlueprintCallable)
	void Cleartraces();

	UFUNCTION(BlueprintCallable)
	UTraceSettingInfoObject* Gettraces(int32 Index);

	// traces end

private:
    PBMsg::CSTraceSysRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
