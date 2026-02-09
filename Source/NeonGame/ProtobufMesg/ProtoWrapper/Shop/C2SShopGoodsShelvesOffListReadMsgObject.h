// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SShopGoodsShelvesOffListReadMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SShopGoodsShelvesOffListReadMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SShopGoodsShelvesOffListReadMsgObject();
    virtual ~UC2SShopGoodsShelvesOffListReadMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SShopGoodsShelvesOffListReadMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SShopGoodsShelvesOffListReadMsg; }
	
	// ShopID start

	UFUNCTION(BlueprintCallable)
	int32 GetShopID() const;

	UFUNCTION(BlueprintCallable)
	void SetShopID(int32 Value);

	// ShopID end

private:
    PBMsg::C2SShopGoodsShelvesOffListReadMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
