// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SModifueRoomMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SModifueRoomMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SModifueRoomMsgObject();
    virtual ~UC2SModifueRoomMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SModifueRoomMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SModifueRoomMsg; }
	
	// DataType start

	UFUNCTION(BlueprintCallable)
	int32 GetDataType() const;

	UFUNCTION(BlueprintCallable)
	void SetDataType(int32 Value);

	// DataType end

	// IntValue start

	UFUNCTION(BlueprintCallable)
	int32 GetIntValue() const;

	UFUNCTION(BlueprintCallable)
	void SetIntValue(int32 Value);

	// IntValue end

	// StrValue start

	UFUNCTION(BlueprintCallable)
	FString GetStrValue() const;

	UFUNCTION(BlueprintCallable)
	void SetStrValue(const FString& Value);

	// StrValue end

private:
    PBMsg::C2SModifueRoomMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
