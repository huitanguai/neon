// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/DSInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CReqDSListMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CReqDSListMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CReqDSListMsgObject();
    virtual ~US2CReqDSListMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CReqDSListMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CReqDSListMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// DSInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeDSInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyDSInfoList();

	UFUNCTION(BlueprintCallable)
	UDSInfoObject* AddDSInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearDSInfoList();

	UFUNCTION(BlueprintCallable)
	UDSInfoObject* GetDSInfoList(int32 Index);

	// DSInfoList end

private:
    PBMsg::S2CReqDSListMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
