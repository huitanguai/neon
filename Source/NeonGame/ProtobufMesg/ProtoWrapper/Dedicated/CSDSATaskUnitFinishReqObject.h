// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSDSATaskUnitFinishReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSDSATaskUnitFinishReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSDSATaskUnitFinishReqObject();
    virtual ~UCSDSATaskUnitFinishReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSDSATaskUnitFinishReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSDSATaskUnitFinishReq; }
	
	// ds_id start

	UFUNCTION(BlueprintCallable)
	int32 Getds_id() const;

	UFUNCTION(BlueprintCallable)
	void Setds_id(int32 Value);

	// ds_id end

	// config_id start

	UFUNCTION(BlueprintCallable)
	int32 Getconfig_id() const;

	UFUNCTION(BlueprintCallable)
	void Setconfig_id(int32 Value);

	// config_id end

	// task_unit_id start

	UFUNCTION(BlueprintCallable)
	int32 Gettask_unit_id() const;

	UFUNCTION(BlueprintCallable)
	void Settask_unit_id(int32 Value);

	// task_unit_id end

	// player_id start

	UFUNCTION(BlueprintCallable)
	int64 Getplayer_id() const;

	UFUNCTION(BlueprintCallable)
	void Setplayer_id(int64 Value);

	// player_id end

private:
    PBMsg::CSDSATaskUnitFinishReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
