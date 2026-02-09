// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SShopItemPurchaseMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SShopItemPurchaseMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SShopItemPurchaseMsgObject();
    virtual ~UC2SShopItemPurchaseMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SShopItemPurchaseMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SShopItemPurchaseMsg; }
	
	// GoodsID start

	UFUNCTION(BlueprintCallable)
	int32 GetGoodsID() const;

	UFUNCTION(BlueprintCallable)
	void SetGoodsID(int32 Value);

	// GoodsID end

	// Count start

	UFUNCTION(BlueprintCallable)
	int32 GetCount() const;

	UFUNCTION(BlueprintCallable)
	void SetCount(int32 Value);

	// Count end

private:
    PBMsg::C2SShopItemPurchaseMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
