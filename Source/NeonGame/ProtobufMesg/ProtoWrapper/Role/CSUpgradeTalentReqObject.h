// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSUpgradeTalentReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSUpgradeTalentReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSUpgradeTalentReqObject();
    virtual ~UCSUpgradeTalentReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSUpgradeTalentReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSUpgradeTalentReq; }
	
	// TalentId start

	UFUNCTION(BlueprintCallable)
	int32 GetTalentId() const;

	UFUNCTION(BlueprintCallable)
	void SetTalentId(int32 Value);

	// TalentId end

private:
    PBMsg::CSUpgradeTalentReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
