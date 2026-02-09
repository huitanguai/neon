// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SDSNtyPullUpMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SDSNtyPullUpMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SDSNtyPullUpMsgObject();
    virtual ~UC2SDSNtyPullUpMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SDSNtyPullUpMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SDSNtyPullUpMsg; }
	
	// DSID start

	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// DSID end

	// IP start

	UFUNCTION(BlueprintCallable)
	FString GetIP() const;

	UFUNCTION(BlueprintCallable)
	void SetIP(const FString& Value);

	// IP end

	// Port start

	UFUNCTION(BlueprintCallable)
	int32 GetPort() const;

	UFUNCTION(BlueprintCallable)
	void SetPort(int32 Value);

	// Port end

	// UniqueId start

	UFUNCTION(BlueprintCallable)
	FString GetUniqueId() const;

	UFUNCTION(BlueprintCallable)
	void SetUniqueId(const FString& Value);

	// UniqueId end

	// Pid start

	UFUNCTION(BlueprintCallable)
	FString GetPid() const;

	UFUNCTION(BlueprintCallable)
	void SetPid(const FString& Value);

	// Pid end

private:
    PBMsg::C2SDSNtyPullUpMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
