// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRoleSetNewbieMarkReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRoleSetNewbieMarkReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRoleSetNewbieMarkReqObject();
    virtual ~UCSRoleSetNewbieMarkReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRoleSetNewbieMarkReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRoleSetNewbieMarkReq; }
	
	// NewbieMark start

	UFUNCTION(BlueprintCallable)
	int32 GetNewbieMark() const;

	UFUNCTION(BlueprintCallable)
	void SetNewbieMark(int32 Value);

	// NewbieMark end

private:
    PBMsg::CSRoleSetNewbieMarkReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
