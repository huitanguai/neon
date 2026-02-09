// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "DSInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UDSInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UDSInfoObject();
    virtual ~UDSInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::DSInfo* Msg);
	// 获取DSID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetDSID() const;

	// 设置DSID字段的值
	UFUNCTION(BlueprintCallable)
	void SetDSID(int32 Value);

	// 获取MaxPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMaxPlayerCount() const;

	// 设置MaxPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	void SetMaxPlayerCount(int32 Value);

	// 获取MatchedPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMatchedPlayerCount() const;

	// 设置MatchedPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	void SetMatchedPlayerCount(int32 Value);

	// 获取JoinedPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetJoinedPlayerCount() const;

	// 设置JoinedPlayerCount字段的值
	UFUNCTION(BlueprintCallable)
	void SetJoinedPlayerCount(int32 Value);

	// 获取IsValid字段的值
	UFUNCTION(BlueprintCallable)
	bool GetIsValid() const;

	// 设置IsValid字段的值
	UFUNCTION(BlueprintCallable)
	void SetIsValid(bool Value);

	// 获取IsMatched字段的值
	UFUNCTION(BlueprintCallable)
	bool GetIsMatched() const;

	// 设置IsMatched字段的值
	UFUNCTION(BlueprintCallable)
	void SetIsMatched(bool Value);

	// 获取IP字段的值
	UFUNCTION(BlueprintCallable)
	FString GetIP() const;

	// 设置IP字段的值
	UFUNCTION(BlueprintCallable)
	void SetIP(const FString& Value);

	// 获取Port字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetPort() const;

	// 设置Port字段的值
	UFUNCTION(BlueprintCallable)
	void SetPort(int32 Value);

	// 获取UniqueId字段的值
	UFUNCTION(BlueprintCallable)
	FString GetUniqueId() const;

	// 设置UniqueId字段的值
	UFUNCTION(BlueprintCallable)
	void SetUniqueId(const FString& Value);

	// 获取Pid字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetPid() const;

	// 设置Pid字段的值
	UFUNCTION(BlueprintCallable)
	void SetPid(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UDSInfoObject* CreateFrom(UDSInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UDSInfoObject* Dest) const;
		
	virtual PBMsg::DSInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::DSInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
