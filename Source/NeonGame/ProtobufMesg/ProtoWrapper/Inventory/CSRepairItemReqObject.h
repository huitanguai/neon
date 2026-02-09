// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRepairItemReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRepairItemReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRepairItemReqObject();
    virtual ~UCSRepairItemReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRepairItemReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRepairItemReq; }
	
	// GridPos start

	UFUNCTION(BlueprintCallable)
	int32 SizeGridPos();

	UFUNCTION(BlueprintCallable)
	bool EmptyGridPos();

	UFUNCTION(BlueprintCallable)
	void AddGridPos(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearGridPos();

	UFUNCTION(BlueprintCallable)
	int32 GetGridPos(const int32 Index);

	// GridPos end

private:
    PBMsg::CSRepairItemReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
