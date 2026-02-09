// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SQueryRoomListMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SQueryRoomListMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SQueryRoomListMsgObject();
    virtual ~UC2SQueryRoomListMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SQueryRoomListMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SQueryRoomListMsg; }
	
	// Difficulty start

	UFUNCTION(BlueprintCallable)
	int32 GetDifficulty() const;

	UFUNCTION(BlueprintCallable)
	void SetDifficulty(int32 Value);

	// Difficulty end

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

private:
    PBMsg::C2SQueryRoomListMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
