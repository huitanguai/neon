// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ShopItemPurchaseParamObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ShopItemPurchaseRecordObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CShopBatchItemPurchaseMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CShopBatchItemPurchaseMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CShopBatchItemPurchaseMsgObject();
    virtual ~US2CShopBatchItemPurchaseMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CShopBatchItemPurchaseMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CShopBatchItemPurchaseMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// SuccessList start

	UFUNCTION(BlueprintCallable)
	int32 SizeSuccessList();

	UFUNCTION(BlueprintCallable)
	bool EmptySuccessList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* AddSuccessList();

	UFUNCTION(BlueprintCallable)
	void ClearSuccessList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* GetSuccessList(int32 Index);

	// SuccessList end

	// FailureList start

	UFUNCTION(BlueprintCallable)
	int32 SizeFailureList();

	UFUNCTION(BlueprintCallable)
	bool EmptyFailureList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* AddFailureList();

	UFUNCTION(BlueprintCallable)
	void ClearFailureList();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* GetFailureList(int32 Index);

	// FailureList end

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
    PBMsg::S2CShopBatchItemPurchaseMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
