// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SJoinRoomMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SJoinRoomMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SJoinRoomMsgObject();
    virtual ~UC2SJoinRoomMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SJoinRoomMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SJoinRoomMsg; }
	
	// RoomId start

	UFUNCTION(BlueprintCallable)
	int64 GetRoomId() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomId(int64 Value);

	// RoomId end

	// Password start

	UFUNCTION(BlueprintCallable)
	FString GetPassword() const;

	UFUNCTION(BlueprintCallable)
	void SetPassword(const FString& Value);

	// Password end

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
    PBMsg::C2SJoinRoomMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
