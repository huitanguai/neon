// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/BattleRecordInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRoleBattleRecordNtfObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRoleBattleRecordNtfObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRoleBattleRecordNtfObject();
    virtual ~UCSRoleBattleRecordNtfObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRoleBattleRecordNtfObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRoleBattleRecordNtf; }
	
	// Record start

	UFUNCTION(BlueprintCallable)
	UBattleRecordInfoObject* MutableRecord();

	// Record end

private:
    PBMsg::CSRoleBattleRecordNtf ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
