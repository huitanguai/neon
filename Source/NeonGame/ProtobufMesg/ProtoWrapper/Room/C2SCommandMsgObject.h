// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SCommandMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SCommandMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SCommandMsgObject();
    virtual ~UC2SCommandMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SCommandMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SCommandMsg; }
	
	// CommandText start

	UFUNCTION(BlueprintCallable)
	FString GetCommandText() const;

	UFUNCTION(BlueprintCallable)
	void SetCommandText(const FString& Value);

	// CommandText end

	// DsIp start

	UFUNCTION(BlueprintCallable)
	FString GetDsIp() const;

	UFUNCTION(BlueprintCallable)
	void SetDsIp(const FString& Value);

	// DsIp end

	// DsPort start

	UFUNCTION(BlueprintCallable)
	int32 GetDsPort() const;

	UFUNCTION(BlueprintCallable)
	void SetDsPort(int32 Value);

	// DsPort end

private:
    PBMsg::C2SCommandMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
