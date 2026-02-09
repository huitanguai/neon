// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RewardItemInfoObject.h"

#include "SettleInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API USettleInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    USettleInfoObject();
    virtual ~USettleInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::SettleInfo* Msg);
	// 获取PlayerUid字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUid() const;

	// 设置PlayerUid字段的值
	UFUNCTION(BlueprintCallable)
	void SetPlayerUid(int64 Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeRewardItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyRewardItemList();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* AddRewardItemList();

	UFUNCTION(BlueprintCallable)
	void ClearRewardItemList();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* GetRewardItemList(int32 Index);

	// 获取Result字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetResult() const;

	// 设置Result字段的值
	UFUNCTION(BlueprintCallable)
	void SetResult(int32 Value);

	// 获取StartTime字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetStartTime() const;

	// 设置StartTime字段的值
	UFUNCTION(BlueprintCallable)
	void SetStartTime(int64 Value);

	// 获取EndTime字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetEndTime() const;

	// 设置EndTime字段的值
	UFUNCTION(BlueprintCallable)
	void SetEndTime(int64 Value);

	// 获取Obtain字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetObtain() const;

	// 设置Obtain字段的值
	UFUNCTION(BlueprintCallable)
	void SetObtain(int32 Value);

	// 获取Benefit字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetBenefit() const;

	// 设置Benefit字段的值
	UFUNCTION(BlueprintCallable)
	void SetBenefit(int32 Value);

	// 获取Level字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetLevel() const;

	// 设置Level字段的值
	UFUNCTION(BlueprintCallable)
	void SetLevel(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static USettleInfoObject* CreateFrom(USettleInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(USettleInfoObject* Dest) const;
		
	virtual PBMsg::SettleInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::SettleInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
