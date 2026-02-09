// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/FriendChatMsgCountObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatNewFriendMsgRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatNewFriendMsgRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatNewFriendMsgRspObject();
    virtual ~UCSChatNewFriendMsgRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatNewFriendMsgRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatNewFriendMsgRsp; }
	
	// error_code start

	UFUNCTION(BlueprintCallable)
	int32 Geterror_code() const;

	UFUNCTION(BlueprintCallable)
	void Seterror_code(int32 Value);

	// error_code end

	// count_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizecount_list();

	UFUNCTION(BlueprintCallable)
	bool Emptycount_list();

	UFUNCTION(BlueprintCallable)
	UFriendChatMsgCountObject* Addcount_list();

	UFUNCTION(BlueprintCallable)
	void Clearcount_list();

	UFUNCTION(BlueprintCallable)
	UFriendChatMsgCountObject* Getcount_list(int32 Index);

	// count_list end

private:
    PBMsg::CSChatNewFriendMsgRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
