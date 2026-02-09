// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2STestPbMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2STestPbMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2STestPbMsgObject();
    virtual ~UC2STestPbMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2STestPbMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2STestPbMsg; }
	
	// TestStr start

	UFUNCTION(BlueprintCallable)
	FString GetTestStr() const;

	UFUNCTION(BlueprintCallable)
	void SetTestStr(const FString& Value);

	// TestStr end

	// TestBytes start

	UFUNCTION(BlueprintCallable)
	TArray<uint8> GetTestBytes();

	UFUNCTION(BlueprintCallable)
	void SetTestBytes(const TArray<uint8>& Value);

	// TestBytes end

	// TestIntA start

	UFUNCTION(BlueprintCallable)
	int64 GetTestIntA() const;

	UFUNCTION(BlueprintCallable)
	void SetTestIntA(int64 Value);

	// TestIntA end

	// TestInt start

	UFUNCTION(BlueprintCallable)
	int32 GetTestInt() const;

	UFUNCTION(BlueprintCallable)
	void SetTestInt(int32 Value);

	// TestInt end

	// maptest start

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetmaptestKeys();

	UFUNCTION(BlueprintCallable)
	int32 GetmaptestValue(const int32 Key);

	UFUNCTION(BlueprintCallable)
	void SetmaptestValue(const int32 Key, const int32 Value);

	UFUNCTION(BlueprintCallable)
	bool Emptymaptest();

	UFUNCTION(BlueprintCallable)
	void Clearmaptest();

	UFUNCTION(BlueprintCallable)
	bool Containsmaptest(int32 Key);

	// maptest end

	// repeatedInt start

	UFUNCTION(BlueprintCallable)
	int32 SizerepeatedInt();

	UFUNCTION(BlueprintCallable)
	bool EmptyrepeatedInt();

	UFUNCTION(BlueprintCallable)
	void AddrepeatedInt(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearrepeatedInt();

	UFUNCTION(BlueprintCallable)
	int32 GetrepeatedInt(const int32 Index);

	// repeatedInt end

	// testopt start

	UFUNCTION(BlueprintCallable)
	bool Hastestopt();

	UFUNCTION(BlueprintCallable)
	int32 Gettestopt();

	UFUNCTION(BlueprintCallable)
	void Settestopt(int32 Value);

	UFUNCTION(BlueprintCallable)
	void Cleartestopt();

	// testopt end

private:
    PBMsg::C2STestPbMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
