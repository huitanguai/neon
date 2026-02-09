// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2COpenGameMidwayMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2COpenGameMidwayMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2COpenGameMidwayMsgObject();
    virtual ~US2COpenGameMidwayMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2COpenGameMidwayMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2COpenGameMidwayMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// DSIP start

	UFUNCTION(BlueprintCallable)
	FString GetDSIP() const;

	UFUNCTION(BlueprintCallable)
	void SetDSIP(const FString& Value);

	// DSIP end

	// DSPort start

	UFUNCTION(BlueprintCallable)
	int32 GetDSPort() const;

	UFUNCTION(BlueprintCallable)
	void SetDSPort(int32 Value);

	// DSPort end

private:
    PBMsg::S2COpenGameMidwayMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
