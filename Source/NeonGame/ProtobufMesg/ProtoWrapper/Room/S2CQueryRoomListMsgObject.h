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
#include "S2CQueryRoomListMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CQueryRoomListMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CQueryRoomListMsgObject();
    virtual ~US2CQueryRoomListMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CQueryRoomListMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CQueryRoomListMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// Difficulty start

	UFUNCTION(BlueprintCallable)
	int32 GetDifficulty() const;

	UFUNCTION(BlueprintCallable)
	void SetDifficulty(int32 Value);

	// Difficulty end

	// RoomInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeRoomInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyRoomInfoList();

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* AddRoomInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearRoomInfoList();

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* GetRoomInfoList(int32 Index);

	// RoomInfoList end

	// LocatedRoomInfo start

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* MutableLocatedRoomInfo();

	// LocatedRoomInfo end

	// MissLastRoom start

	UFUNCTION(BlueprintCallable)
	int32 GetMissLastRoom() const;

	UFUNCTION(BlueprintCallable)
	void SetMissLastRoom(int32 Value);

	// MissLastRoom end

private:
    PBMsg::S2CQueryRoomListMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
