// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoleInitInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CInternalAccountLoginMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CInternalAccountLoginMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CInternalAccountLoginMsgObject();
    virtual ~US2CInternalAccountLoginMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CInternalAccountLoginMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CInternalAccountLoginMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// CreatedRoleInfo start

	UFUNCTION(BlueprintCallable)
	bool HasCreatedRoleInfo();

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableCreatedRoleInfo();

	// CreatedRoleInfo end

	// RoleInitInfo start

	UFUNCTION(BlueprintCallable)
	URoleInitInfoObject* MutableRoleInitInfo();

	// RoleInitInfo end

	// InnerToken start

	UFUNCTION(BlueprintCallable)
	FString GetInnerToken() const;

	UFUNCTION(BlueprintCallable)
	void SetInnerToken(const FString& Value);

	// InnerToken end

private:
    PBMsg::S2CInternalAccountLoginMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
