// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CTestPbMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CTestPbMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CTestPbMsgObject();
    virtual ~US2CTestPbMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CTestPbMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CTestPbMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode() const;

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// UserInfo start

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableUserInfo();

	// UserInfo end

	// MapTest start

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetMapTestKeys();

	UFUNCTION(BlueprintCallable)
	int32 GetMapTestValue(const int32 Key);

	UFUNCTION(BlueprintCallable)
	void SetMapTestValue(const int32 Key, const int32 Value);

	UFUNCTION(BlueprintCallable)
	bool EmptyMapTest();

	UFUNCTION(BlueprintCallable)
	void ClearMapTest();

	UFUNCTION(BlueprintCallable)
	bool ContainsMapTest(int32 Key);

	// MapTest end

	// MapUser start

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetMapUserKeys();

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* GetMapUserValue(const int32 Key);

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* InsertMapUser(const int32 Key);

	UFUNCTION(BlueprintCallable)
	bool EmptyMapUser();

	UFUNCTION(BlueprintCallable)
	void ClearMapUser();

	UFUNCTION(BlueprintCallable)
	bool ContainsMapUser(int32 Key);

	// MapUser end

	// RepeatedInt start

	UFUNCTION(BlueprintCallable)
	int32 SizeRepeatedInt();

	UFUNCTION(BlueprintCallable)
	bool EmptyRepeatedInt();

	UFUNCTION(BlueprintCallable)
	void AddRepeatedInt(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearRepeatedInt();

	UFUNCTION(BlueprintCallable)
	int32 GetRepeatedInt(const int32 Index);

	// RepeatedInt end

	// RepeatedUserInfo start

	UFUNCTION(BlueprintCallable)
	int32 SizeRepeatedUserInfo();

	UFUNCTION(BlueprintCallable)
	bool EmptyRepeatedUserInfo();

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* AddRepeatedUserInfo();

	UFUNCTION(BlueprintCallable)
	void ClearRepeatedUserInfo();

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* GetRepeatedUserInfo(int32 Index);

	// RepeatedUserInfo end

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

	// TestOptUser start

	UFUNCTION(BlueprintCallable)
	bool HasTestOptUser();

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableTestOptUser();

	// TestOptUser end

	// TestByte start

	UFUNCTION(BlueprintCallable)
	TArray<uint8> GetTestByte();

	UFUNCTION(BlueprintCallable)
	void SetTestByte(const TArray<uint8>& Value);

	// TestByte end

	// TestStr start

	UFUNCTION(BlueprintCallable)
	FString GetTestStr() const;

	UFUNCTION(BlueprintCallable)
	void SetTestStr(const FString& Value);

	// TestStr end

private:
    PBMsg::S2CTestPbMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
