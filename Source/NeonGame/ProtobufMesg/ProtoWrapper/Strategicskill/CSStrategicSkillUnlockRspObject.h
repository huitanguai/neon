// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/StrategicSkillInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/StrategicSkill.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSStrategicSkillUnlockRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSStrategicSkillUnlockRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSStrategicSkillUnlockRspObject();
    virtual ~UCSStrategicSkillUnlockRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSStrategicSkillUnlockRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSStrategicSkillUnlockRsp; }
	
	// error_code start

	UFUNCTION(BlueprintCallable)
	int32 Geterror_code() const;

	UFUNCTION(BlueprintCallable)
	void Seterror_code(int32 Value);

	// error_code end

	// skill_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizeskill_list();

	UFUNCTION(BlueprintCallable)
	bool Emptyskill_list();

	UFUNCTION(BlueprintCallable)
	UStrategicSkillInfoObject* Addskill_list();

	UFUNCTION(BlueprintCallable)
	void Clearskill_list();

	UFUNCTION(BlueprintCallable)
	UStrategicSkillInfoObject* Getskill_list(int32 Index);

	// skill_list end

private:
    PBMsg::CSStrategicSkillUnlockRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
