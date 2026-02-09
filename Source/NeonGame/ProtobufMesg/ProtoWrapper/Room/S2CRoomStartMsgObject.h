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
#include "S2CRoomStartMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CRoomStartMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CRoomStartMsgObject();
    virtual ~US2CRoomStartMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CRoomStartMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CRoomStartMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// MapName start

	UFUNCTION(BlueprintCallable)
	FString GetMapName() const;

	UFUNCTION(BlueprintCallable)
	void SetMapName(const FString& Value);

	// MapName end

	// DownloadLink start

	UFUNCTION(BlueprintCallable)
	FString GetDownloadLink() const;

	UFUNCTION(BlueprintCallable)
	void SetDownloadLink(const FString& Value);

	// DownloadLink end

	// LocatedRoomInfo start

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* MutableLocatedRoomInfo();

	// LocatedRoomInfo end

	// CustomMap start

	UFUNCTION(BlueprintCallable)
	FString GetCustomMap() const;

	UFUNCTION(BlueprintCallable)
	void SetCustomMap(const FString& Value);

	// CustomMap end

private:
    PBMsg::S2CRoomStartMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
