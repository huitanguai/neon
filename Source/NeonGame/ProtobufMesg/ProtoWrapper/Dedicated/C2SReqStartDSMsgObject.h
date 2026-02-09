// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SReqStartDSMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SReqStartDSMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SReqStartDSMsgObject();
    virtual ~UC2SReqStartDSMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SReqStartDSMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SReqStartDSMsg; }
	
	// DsCount start

	UFUNCTION(BlueprintCallable)
	int32 GetDsCount() const;

	UFUNCTION(BlueprintCallable)
	void SetDsCount(int32 Value);

	// DsCount end

	// SpecifyDSIP start

	UFUNCTION(BlueprintCallable)
	FString GetSpecifyDSIP() const;

	UFUNCTION(BlueprintCallable)
	void SetSpecifyDSIP(const FString& Value);

	// SpecifyDSIP end

	// SpecifyDSPort start

	UFUNCTION(BlueprintCallable)
	int32 GetSpecifyDSPort() const;

	UFUNCTION(BlueprintCallable)
	void SetSpecifyDSPort(int32 Value);

	// SpecifyDSPort end

private:
    PBMsg::C2SReqStartDSMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
