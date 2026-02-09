// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSEquipCharacterSkillRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSEquipCharacterSkillRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSEquipCharacterSkillRspObject();
    virtual ~UCSEquipCharacterSkillRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSEquipCharacterSkillRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSEquipCharacterSkillRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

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
    PBMsg::CSEquipCharacterSkillRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
