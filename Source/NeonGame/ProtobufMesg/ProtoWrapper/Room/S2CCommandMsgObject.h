// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CCommandMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CCommandMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CCommandMsgObject();
    virtual ~US2CCommandMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CCommandMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CCommandMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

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
    PBMsg::S2CCommandMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
