// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRoleSearchRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRoleSearchRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRoleSearchRspObject();
    virtual ~UCSRoleSearchRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRoleSearchRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRoleSearchRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// RoleInfo start

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableRoleInfo();

	// RoleInfo end

	// SearchResult start

	UFUNCTION(BlueprintCallable)
	int32 GetSearchResult() const;

	UFUNCTION(BlueprintCallable)
	void SetSearchResult(int32 Value);

	// SearchResult end

private:
    PBMsg::CSRoleSearchRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
