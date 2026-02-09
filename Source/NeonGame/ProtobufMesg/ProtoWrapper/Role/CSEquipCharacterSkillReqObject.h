// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSEquipCharacterSkillReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSEquipCharacterSkillReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSEquipCharacterSkillReqObject();
    virtual ~UCSEquipCharacterSkillReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSEquipCharacterSkillReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSEquipCharacterSkillReq; }
	
	// CharacterId start

	UFUNCTION(BlueprintCallable)
	int32 GetCharacterId() const;

	UFUNCTION(BlueprintCallable)
	void SetCharacterId(int32 Value);

	// CharacterId end

	// SkillId start

	UFUNCTION(BlueprintCallable)
	int32 GetSkillId() const;

	UFUNCTION(BlueprintCallable)
	void SetSkillId(int32 Value);

	// SkillId end

private:
    PBMsg::CSEquipCharacterSkillReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
