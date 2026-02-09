// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SCreateRoomMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SCreateRoomMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SCreateRoomMsgObject();
    virtual ~UC2SCreateRoomMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SCreateRoomMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SCreateRoomMsg; }
	
	// RoomName start

	UFUNCTION(BlueprintCallable)
	FString GetRoomName() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomName(const FString& Value);

	// RoomName end

	// Difficulty start

	UFUNCTION(BlueprintCallable)
	int32 GetDifficulty() const;

	UFUNCTION(BlueprintCallable)
	void SetDifficulty(int32 Value);

	// Difficulty end

	// Password start

	UFUNCTION(BlueprintCallable)
	FString GetPassword() const;

	UFUNCTION(BlueprintCallable)
	void SetPassword(const FString& Value);

	// Password end

	// MapId start

	UFUNCTION(BlueprintCallable)
	int32 GetMapId() const;

	UFUNCTION(BlueprintCallable)
	void SetMapId(int32 Value);

	// MapId end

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
    PBMsg::C2SCreateRoomMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
