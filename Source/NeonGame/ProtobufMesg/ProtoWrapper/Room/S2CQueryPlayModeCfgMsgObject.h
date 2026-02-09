// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/PlayModeCfgObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CQueryPlayModeCfgMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CQueryPlayModeCfgMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CQueryPlayModeCfgMsgObject();
    virtual ~US2CQueryPlayModeCfgMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CQueryPlayModeCfgMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CQueryPlayModeCfgMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// PlayModeCfgList start

	UFUNCTION(BlueprintCallable)
	int32 SizePlayModeCfgList();

	UFUNCTION(BlueprintCallable)
	bool EmptyPlayModeCfgList();

	UFUNCTION(BlueprintCallable)
	UPlayModeCfgObject* AddPlayModeCfgList();

	UFUNCTION(BlueprintCallable)
	void ClearPlayModeCfgList();

	UFUNCTION(BlueprintCallable)
	UPlayModeCfgObject* GetPlayModeCfgList(int32 Index);

	// PlayModeCfgList end

private:
    PBMsg::S2CQueryPlayModeCfgMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
