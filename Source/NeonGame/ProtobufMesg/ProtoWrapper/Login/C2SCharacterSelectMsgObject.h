// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SCharacterSelectMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SCharacterSelectMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SCharacterSelectMsgObject();
    virtual ~UC2SCharacterSelectMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SCharacterSelectMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SCharacterSelectMsg; }
	
	// CharacterConfigID start

	UFUNCTION(BlueprintCallable)
	int32 GetCharacterConfigID() const;

	UFUNCTION(BlueprintCallable)
	void SetCharacterConfigID(int32 Value);

	// CharacterConfigID end

private:
    PBMsg::C2SCharacterSelectMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
