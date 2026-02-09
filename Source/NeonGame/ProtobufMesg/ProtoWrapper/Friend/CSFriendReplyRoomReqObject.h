// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendReplyRoomReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendReplyRoomReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendReplyRoomReqObject();
    virtual ~UCSFriendReplyRoomReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendReplyRoomReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendReplyRoomReq; }
	
	// PlayerUUID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUUID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerUUID(int64 Value);

	// PlayerUUID end

	// PlayerName start

	UFUNCTION(BlueprintCallable)
	FString GetPlayerName() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerName(const FString& Value);

	// PlayerName end

	// RoomId start

	UFUNCTION(BlueprintCallable)
	int64 GetRoomId() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomId(int64 Value);

	// RoomId end

	// ReplyResult start

	UFUNCTION(BlueprintCallable)
	int32 GetReplyResult() const;

	UFUNCTION(BlueprintCallable)
	void SetReplyResult(int32 Value);

	// ReplyResult end

	// DSVersionFlag start

	UFUNCTION(BlueprintCallable)
	FString GetDSVersionFlag() const;

	UFUNCTION(BlueprintCallable)
	void SetDSVersionFlag(const FString& Value);

	// DSVersionFlag end

	// BuildType start

	UFUNCTION(BlueprintCallable)
	FString GetBuildType() const;

	UFUNCTION(BlueprintCallable)
	void SetBuildType(const FString& Value);

	// BuildType end

	// ClientLogFullPath start

	UFUNCTION(BlueprintCallable)
	FString GetClientLogFullPath() const;

	UFUNCTION(BlueprintCallable)
	void SetClientLogFullPath(const FString& Value);

	// ClientLogFullPath end

	// Branch start

	UFUNCTION(BlueprintCallable)
	FString GetBranch() const;

	UFUNCTION(BlueprintCallable)
	void SetBranch(const FString& Value);

	// Branch end

private:
    PBMsg::CSFriendReplyRoomReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
