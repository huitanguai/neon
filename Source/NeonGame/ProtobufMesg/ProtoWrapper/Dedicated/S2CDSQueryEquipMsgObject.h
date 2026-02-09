// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/dedicated.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CDSQueryEquipMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CDSQueryEquipMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CDSQueryEquipMsgObject();
    virtual ~US2CDSQueryEquipMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CDSQueryEquipMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CDSQueryEquipMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// PlayerUidList start

	UFUNCTION(BlueprintCallable)
	int32 SizePlayerUidList();

	UFUNCTION(BlueprintCallable)
	bool EmptyPlayerUidList();

	UFUNCTION(BlueprintCallable)
	void AddPlayerUidList(int64 Value);

	UFUNCTION(BlueprintCallable)
	void ClearPlayerUidList();

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUidList(const int32 Index);

	// PlayerUidList end

private:
    PBMsg::S2CDSQueryEquipMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
