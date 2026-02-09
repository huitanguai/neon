// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSCraftItemReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSCraftItemReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSCraftItemReqObject();
    virtual ~UCSCraftItemReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSCraftItemReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSCraftItemReq; }
	
	// ItemCfgID start

	UFUNCTION(BlueprintCallable)
	int32 GetItemCfgID() const;

	UFUNCTION(BlueprintCallable)
	void SetItemCfgID(int32 Value);

	// ItemCfgID end

	// ItemNum start

	UFUNCTION(BlueprintCallable)
	int32 GetItemNum() const;

	UFUNCTION(BlueprintCallable)
	void SetItemNum(int32 Value);

	// ItemNum end

private:
    PBMsg::CSCraftItemReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
