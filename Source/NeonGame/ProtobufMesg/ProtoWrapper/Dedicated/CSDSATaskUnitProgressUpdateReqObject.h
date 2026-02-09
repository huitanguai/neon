// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskUpdateProgressInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSDSATaskUnitProgressUpdateReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSDSATaskUnitProgressUpdateReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSDSATaskUnitProgressUpdateReqObject();
    virtual ~UCSDSATaskUnitProgressUpdateReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSDSATaskUnitProgressUpdateReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSDSATaskUnitProgressUpdateReq; }
	
	// ds_id start

	UFUNCTION(BlueprintCallable)
	int32 Getds_id() const;

	UFUNCTION(BlueprintCallable)
	void Setds_id(int32 Value);

	// ds_id end

	// update_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizeupdate_list();

	UFUNCTION(BlueprintCallable)
	bool Emptyupdate_list();

	UFUNCTION(BlueprintCallable)
	UTaskUpdateProgressInfoObject* Addupdate_list();

	UFUNCTION(BlueprintCallable)
	void Clearupdate_list();

	UFUNCTION(BlueprintCallable)
	UTaskUpdateProgressInfoObject* Getupdate_list(int32 Index);

	// update_list end

private:
    PBMsg::CSDSATaskUnitProgressUpdateReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
