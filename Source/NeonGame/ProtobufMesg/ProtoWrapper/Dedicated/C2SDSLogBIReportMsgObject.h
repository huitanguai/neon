// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/BILogFlowObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SDSLogBIReportMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SDSLogBIReportMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SDSLogBIReportMsgObject();
    virtual ~UC2SDSLogBIReportMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SDSLogBIReportMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SDSLogBIReportMsg; }
	
	// Logs start

	UFUNCTION(BlueprintCallable)
	int32 SizeLogs();

	UFUNCTION(BlueprintCallable)
	bool EmptyLogs();

	UFUNCTION(BlueprintCallable)
	UBILogFlowObject* AddLogs();

	UFUNCTION(BlueprintCallable)
	void ClearLogs();

	UFUNCTION(BlueprintCallable)
	UBILogFlowObject* GetLogs(int32 Index);

	// Logs end

	// DSID start

	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// DSID end

	// PlayerID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerID(int64 Value);

	// PlayerID end

private:
    PBMsg::C2SDSLogBIReportMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
