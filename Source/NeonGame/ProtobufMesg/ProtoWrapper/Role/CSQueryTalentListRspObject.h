// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TalentInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSQueryTalentListRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSQueryTalentListRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSQueryTalentListRspObject();
    virtual ~UCSQueryTalentListRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSQueryTalentListRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSQueryTalentListRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// TalentInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeTalentInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyTalentInfoList();

	UFUNCTION(BlueprintCallable)
	UTalentInfoObject* AddTalentInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearTalentInfoList();

	UFUNCTION(BlueprintCallable)
	UTalentInfoObject* GetTalentInfoList(int32 Index);

	// TalentInfoList end

private:
    PBMsg::CSQueryTalentListRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
