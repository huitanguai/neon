// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ShopItemPurchaseRecordObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CShopItemPurchaseMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CShopItemPurchaseMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CShopItemPurchaseMsgObject();
    virtual ~US2CShopItemPurchaseMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CShopItemPurchaseMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CShopItemPurchaseMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// ItemPurchaseRecord start

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseRecordObject* MutableItemPurchaseRecord();

	// ItemPurchaseRecord end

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
    PBMsg::S2CShopItemPurchaseMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
