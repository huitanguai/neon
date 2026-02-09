// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CNotifyRoomStartMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CNotifyRoomStartMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CNotifyRoomStartMsgObject();
    virtual ~US2CNotifyRoomStartMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CNotifyRoomStartMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CNotifyRoomStartMsg; }
	
	// DSIP start

	UFUNCTION(BlueprintCallable)
	FString GetDSIP() const;

	UFUNCTION(BlueprintCallable)
	void SetDSIP(const FString& Value);

	// DSIP end

	// DSPort start

	UFUNCTION(BlueprintCallable)
	int32 GetDSPort() const;

	UFUNCTION(BlueprintCallable)
	void SetDSPort(int32 Value);

	// DSPort end

	// DsLogFullPath start

	UFUNCTION(BlueprintCallable)
	FString GetDsLogFullPath() const;

	UFUNCTION(BlueprintCallable)
	void SetDsLogFullPath(const FString& Value);

	// DsLogFullPath end

	// DownloadLink start

	UFUNCTION(BlueprintCallable)
	FString GetDownloadLink() const;

	UFUNCTION(BlueprintCallable)
	void SetDownloadLink(const FString& Value);

	// DownloadLink end

	// MapName start

	UFUNCTION(BlueprintCallable)
	FString GetMapName() const;

	UFUNCTION(BlueprintCallable)
	void SetMapName(const FString& Value);

	// MapName end

	// CustomMap start

	UFUNCTION(BlueprintCallable)
	FString GetCustomMap() const;

	UFUNCTION(BlueprintCallable)
	void SetCustomMap(const FString& Value);

	// CustomMap end

private:
    PBMsg::S2CNotifyRoomStartMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
