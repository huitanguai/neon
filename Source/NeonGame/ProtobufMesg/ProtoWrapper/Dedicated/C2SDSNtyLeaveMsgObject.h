// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SDSNtyLeaveMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SDSNtyLeaveMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SDSNtyLeaveMsgObject();
    virtual ~UC2SDSNtyLeaveMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SDSNtyLeaveMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SDSNtyLeaveMsg; }
	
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
    PBMsg::C2SDSNtyLeaveMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
