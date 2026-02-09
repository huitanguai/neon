// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CCreateRoomMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CCreateRoomMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CCreateRoomMsgObject();
    virtual ~US2CCreateRoomMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CCreateRoomMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CCreateRoomMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// RoomInfo start

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* MutableRoomInfo();

	// RoomInfo end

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

	// RoomLogFullPath start

	UFUNCTION(BlueprintCallable)
	FString GetRoomLogFullPath() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomLogFullPath(const FString& Value);

	// RoomLogFullPath end

	// Branch start

	UFUNCTION(BlueprintCallable)
	FString GetBranch() const;

	UFUNCTION(BlueprintCallable)
	void SetBranch(const FString& Value);

	// Branch end

	// AudioSDKToken start

	UFUNCTION(BlueprintCallable)
	FString GetAudioSDKToken() const;

	UFUNCTION(BlueprintCallable)
	void SetAudioSDKToken(const FString& Value);

	// AudioSDKToken end

private:
    PBMsg::S2CCreateRoomMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
