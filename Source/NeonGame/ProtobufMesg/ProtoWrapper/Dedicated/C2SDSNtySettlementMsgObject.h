// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/SettleInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SDSNtySettlementMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SDSNtySettlementMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SDSNtySettlementMsgObject();
    virtual ~UC2SDSNtySettlementMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SDSNtySettlementMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SDSNtySettlementMsg; }
	
	// DSID start

	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// DSID end

	// SettleInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeSettleInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptySettleInfoList();

	UFUNCTION(BlueprintCallable)
	USettleInfoObject* AddSettleInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearSettleInfoList();

	UFUNCTION(BlueprintCallable)
	USettleInfoObject* GetSettleInfoList(int32 Index);

	// SettleInfoList end

	// map_id start

	UFUNCTION(BlueprintCallable)
	int32 Getmap_id() const;

	UFUNCTION(BlueprintCallable)
	void Setmap_id(int32 Value);

	// map_id end

private:
    PBMsg::C2SDSNtySettlementMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
