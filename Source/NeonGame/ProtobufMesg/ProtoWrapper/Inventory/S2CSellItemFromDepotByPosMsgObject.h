// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CSellItemFromDepotByPosMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CSellItemFromDepotByPosMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CSellItemFromDepotByPosMsgObject();
    virtual ~US2CSellItemFromDepotByPosMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CSellItemFromDepotByPosMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CSellItemFromDepotByPosMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// ItemCfgID start

	UFUNCTION(BlueprintCallable)
	int32 GetItemCfgID() const;

	UFUNCTION(BlueprintCallable)
	void SetItemCfgID(int32 Value);

	// ItemCfgID end

	// SellCount start

	UFUNCTION(BlueprintCallable)
	int32 GetSellCount() const;

	UFUNCTION(BlueprintCallable)
	void SetSellCount(int32 Value);

	// SellCount end

private:
    PBMsg::S2CSellItemFromDepotByPosMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
