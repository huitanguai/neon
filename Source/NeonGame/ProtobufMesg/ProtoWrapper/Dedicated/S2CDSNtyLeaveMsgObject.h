// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CDSNtyLeaveMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CDSNtyLeaveMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CDSNtyLeaveMsgObject();
    virtual ~US2CDSNtyLeaveMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CDSNtyLeaveMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CDSNtyLeaveMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// DSID start

	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// DSID end

	// PlayerUid start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUid() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerUid(int64 Value);

	// PlayerUid end

	// Reason start

	UFUNCTION(BlueprintCallable)
	int32 GetReason() const;

	UFUNCTION(BlueprintCallable)
	void SetReason(int32 Value);

	// Reason end

private:
    PBMsg::S2CDSNtyLeaveMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
