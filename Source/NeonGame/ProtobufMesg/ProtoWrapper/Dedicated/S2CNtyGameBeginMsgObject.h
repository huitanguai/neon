// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/DSInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/PlayerInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CNtyGameBeginMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CNtyGameBeginMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CNtyGameBeginMsgObject();
    virtual ~US2CNtyGameBeginMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CNtyGameBeginMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CNtyGameBeginMsg; }
	
	// DSInfo start

	UFUNCTION(BlueprintCallable)
	UDSInfoObject* MutableDSInfo();

	// DSInfo end

	// PlayerInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizePlayerInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyPlayerInfoList();

	UFUNCTION(BlueprintCallable)
	UPlayerInfoObject* AddPlayerInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearPlayerInfoList();

	UFUNCTION(BlueprintCallable)
	UPlayerInfoObject* GetPlayerInfoList(int32 Index);

	// PlayerInfoList end

private:
    PBMsg::S2CNtyGameBeginMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
