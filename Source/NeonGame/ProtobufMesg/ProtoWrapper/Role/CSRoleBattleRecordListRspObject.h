// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/BattleRecordInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRoleBattleRecordListRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRoleBattleRecordListRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRoleBattleRecordListRspObject();
    virtual ~UCSRoleBattleRecordListRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRoleBattleRecordListRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRoleBattleRecordListRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// RecordList start

	UFUNCTION(BlueprintCallable)
	int32 SizeRecordList();

	UFUNCTION(BlueprintCallable)
	bool EmptyRecordList();

	UFUNCTION(BlueprintCallable)
	UBattleRecordInfoObject* AddRecordList();

	UFUNCTION(BlueprintCallable)
	void ClearRecordList();

	UFUNCTION(BlueprintCallable)
	UBattleRecordInfoObject* GetRecordList(int32 Index);

	// RecordList end

private:
    PBMsg::CSRoleBattleRecordListRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
