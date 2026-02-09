// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/PlayerTaskGroupInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSDSATaskUnitProgressUpdateRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSDSATaskUnitProgressUpdateRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSDSATaskUnitProgressUpdateRspObject();
    virtual ~UCSDSATaskUnitProgressUpdateRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSDSATaskUnitProgressUpdateRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSDSATaskUnitProgressUpdateRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// update_result start

	UFUNCTION(BlueprintCallable)
	int32 Sizeupdate_result();

	UFUNCTION(BlueprintCallable)
	bool Emptyupdate_result();

	UFUNCTION(BlueprintCallable)
	UPlayerTaskGroupInfoObject* Addupdate_result();

	UFUNCTION(BlueprintCallable)
	void Clearupdate_result();

	UFUNCTION(BlueprintCallable)
	UPlayerTaskGroupInfoObject* Getupdate_result(int32 Index);

	// update_result end

private:
    PBMsg::CSDSATaskUnitProgressUpdateRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
