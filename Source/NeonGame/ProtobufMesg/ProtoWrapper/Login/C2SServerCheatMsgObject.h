// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SServerCheatMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SServerCheatMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SServerCheatMsgObject();
    virtual ~UC2SServerCheatMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SServerCheatMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SServerCheatMsg; }
	
	// Cmd start

	UFUNCTION(BlueprintCallable)
	FString GetCmd() const;

	UFUNCTION(BlueprintCallable)
	void SetCmd(const FString& Value);

	// Cmd end

	// Args start

	UFUNCTION(BlueprintCallable)
	FString GetArgs() const;

	UFUNCTION(BlueprintCallable)
	void SetArgs(const FString& Value);

	// Args end

private:
    PBMsg::C2SServerCheatMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
