// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SAccountLoginMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SAccountLoginMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SAccountLoginMsgObject();
    virtual ~UC2SAccountLoginMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SAccountLoginMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SAccountLoginMsg; }
	
	// IsGuest start

	UFUNCTION(BlueprintCallable)
	bool GetIsGuest() const;

	UFUNCTION(BlueprintCallable)
	void SetIsGuest(bool Value);

	// IsGuest end

	// AccountUUID start

	UFUNCTION(BlueprintCallable)
	FString GetAccountUUID() const;

	UFUNCTION(BlueprintCallable)
	void SetAccountUUID(const FString& Value);

	// AccountUUID end

	// AccessToken start

	UFUNCTION(BlueprintCallable)
	FString GetAccessToken() const;

	UFUNCTION(BlueprintCallable)
	void SetAccessToken(const FString& Value);

	// AccessToken end

	// DeviceID start

	UFUNCTION(BlueprintCallable)
	FString GetDeviceID() const;

	UFUNCTION(BlueprintCallable)
	void SetDeviceID(const FString& Value);

	// DeviceID end

private:
    PBMsg::C2SAccountLoginMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
