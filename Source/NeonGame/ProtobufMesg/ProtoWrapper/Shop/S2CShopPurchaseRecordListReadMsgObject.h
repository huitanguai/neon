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
#include "S2CShopPurchaseRecordListReadMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CShopPurchaseRecordListReadMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CShopPurchaseRecordListReadMsgObject();
    virtual ~US2CShopPurchaseRecordListReadMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CShopPurchaseRecordListReadMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CShopPurchaseRecordListReadMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// ShopID start

	UFUNCTION(BlueprintCallable)
	int32 GetShopID() const;

	UFUNCTION(BlueprintCallable)
	void SetShopID(int32 Value);

	// ShopID end

	// PurchaseRecordList start

	UFUNCTION(BlueprintCallable)
	int32 SizePurchaseRecordList();

	UFUNCTION(BlueprintCallable)
	bool EmptyPurchaseRecordList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseRecordObject* AddPurchaseRecordList();

	UFUNCTION(BlueprintCallable)
	void ClearPurchaseRecordList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseRecordObject* GetPurchaseRecordList(int32 Index);

	// PurchaseRecordList end

private:
    PBMsg::S2CShopPurchaseRecordListReadMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
