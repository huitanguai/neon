// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CShopGoodsShelvesOffListReadMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CShopGoodsShelvesOffListReadMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CShopGoodsShelvesOffListReadMsgObject();
    virtual ~US2CShopGoodsShelvesOffListReadMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CShopGoodsShelvesOffListReadMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CShopGoodsShelvesOffListReadMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// GoodsIDList start

	UFUNCTION(BlueprintCallable)
	int32 SizeGoodsIDList();

	UFUNCTION(BlueprintCallable)
	bool EmptyGoodsIDList();

	UFUNCTION(BlueprintCallable)
	void AddGoodsIDList(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearGoodsIDList();

	UFUNCTION(BlueprintCallable)
	int32 GetGoodsIDList(const int32 Index);

	// GoodsIDList end

private:
    PBMsg::S2CShopGoodsShelvesOffListReadMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
