// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ChatMsgDetailObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatFriendMsgListRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatFriendMsgListRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatFriendMsgListRspObject();
    virtual ~UCSChatFriendMsgListRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatFriendMsgListRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatFriendMsgListRsp; }
	
	// error_code start

	UFUNCTION(BlueprintCallable)
	int32 Geterror_code() const;

	UFUNCTION(BlueprintCallable)
	void Seterror_code(int32 Value);

	// error_code end

	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

	// msg_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizemsg_list();

	UFUNCTION(BlueprintCallable)
	bool Emptymsg_list();

	UFUNCTION(BlueprintCallable)
	UChatMsgDetailObject* Addmsg_list();

	UFUNCTION(BlueprintCallable)
	void Clearmsg_list();

	UFUNCTION(BlueprintCallable)
	UChatMsgDetailObject* Getmsg_list(int32 Index);

	// msg_list end

	// page start

	UFUNCTION(BlueprintCallable)
	int32 Getpage() const;

	UFUNCTION(BlueprintCallable)
	void Setpage(int32 Value);

	// page end

	// max_page start

	UFUNCTION(BlueprintCallable)
	int32 Getmax_page() const;

	UFUNCTION(BlueprintCallable)
	void Setmax_page(int32 Value);

	// max_page end

private:
    PBMsg::CSChatFriendMsgListRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
