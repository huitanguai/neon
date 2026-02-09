// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskGroupInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSDSATaskUnitFinishRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSDSATaskUnitFinishRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSDSATaskUnitFinishRspObject();
    virtual ~UCSDSATaskUnitFinishRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSDSATaskUnitFinishRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSDSATaskUnitFinishRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// task start

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* Mutabletask();

	// task end

	// player_id start

	UFUNCTION(BlueprintCallable)
	int64 Getplayer_id() const;

	UFUNCTION(BlueprintCallable)
	void Setplayer_id(int64 Value);

	// player_id end

private:
    PBMsg::CSDSATaskUnitFinishRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
