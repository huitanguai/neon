// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/StrategicSkill.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSStrategicSkillUnlockReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSStrategicSkillUnlockReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSStrategicSkillUnlockReqObject();
    virtual ~UCSStrategicSkillUnlockReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSStrategicSkillUnlockReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSStrategicSkillUnlockReq; }
	
	// skill_id start

	UFUNCTION(BlueprintCallable)
	int32 Getskill_id() const;

	UFUNCTION(BlueprintCallable)
	void Setskill_id(int32 Value);

	// skill_id end

private:
    PBMsg::CSStrategicSkillUnlockReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
