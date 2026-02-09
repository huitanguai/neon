// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2STaskProgressUpdateMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2STaskProgressUpdateMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2STaskProgressUpdateMsgObject();
    virtual ~UC2STaskProgressUpdateMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2STaskProgressUpdateMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2STaskProgressUpdateMsg; }
	
	// CfgID start

	UFUNCTION(BlueprintCallable)
	int32 GetCfgID() const;

	UFUNCTION(BlueprintCallable)
	void SetCfgID(int32 Value);

	// CfgID end

	// Progress start

	UFUNCTION(BlueprintCallable)
	int32 GetProgress() const;

	UFUNCTION(BlueprintCallable)
	void SetProgress(int32 Value);

	// Progress end

	// PlayerID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerID(int64 Value);

	// PlayerID end

	// DSID start

	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// DSID end

private:
    PBMsg::C2STaskProgressUpdateMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
