// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/CharacterInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/role.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSQueryCharacterListRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSQueryCharacterListRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSQueryCharacterListRspObject();
    virtual ~UCSQueryCharacterListRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSQueryCharacterListRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSQueryCharacterListRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// CharacterInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeCharacterInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyCharacterInfoList();

	UFUNCTION(BlueprintCallable)
	UCharacterInfoObject* AddCharacterInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearCharacterInfoList();

	UFUNCTION(BlueprintCallable)
	UCharacterInfoObject* GetCharacterInfoList(int32 Index);

	// CharacterInfoList end

private:
    PBMsg::CSQueryCharacterListRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
