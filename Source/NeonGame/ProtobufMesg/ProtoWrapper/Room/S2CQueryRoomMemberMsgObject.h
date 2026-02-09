// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomMemberInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CQueryRoomMemberMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CQueryRoomMemberMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CQueryRoomMemberMsgObject();
    virtual ~US2CQueryRoomMemberMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CQueryRoomMemberMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CQueryRoomMemberMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// RoomId start

	UFUNCTION(BlueprintCallable)
	int64 GetRoomId() const;

	UFUNCTION(BlueprintCallable)
	void SetRoomId(int64 Value);

	// RoomId end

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

private:
    PBMsg::S2CQueryRoomMemberMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
