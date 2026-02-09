// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomMemberInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CDSNtyPullUpMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CDSNtyPullUpMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CDSNtyPullUpMsgObject();
    virtual ~US2CDSNtyPullUpMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CDSNtyPullUpMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CDSNtyPullUpMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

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

	// RoomInfo start

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* MutableRoomInfo();

	// RoomInfo end

	// RoomMemberInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeRoomMemberInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyRoomMemberInfoList();

	UFUNCTION(BlueprintCallable)
	URoomMemberInfoObject* AddRoomMemberInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearRoomMemberInfoList();

	UFUNCTION(BlueprintCallable)
	URoomMemberInfoObject* GetRoomMemberInfoList(int32 Index);

	// RoomMemberInfoList end

	// RoomLogFullPath start

	UFUNCTION(BlueprintCallable)
	FString GetRoomLogFullPath() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomLogFullPath(const FString& Value);

	// RoomLogFullPath end

private:
    PBMsg::S2CDSNtyPullUpMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
