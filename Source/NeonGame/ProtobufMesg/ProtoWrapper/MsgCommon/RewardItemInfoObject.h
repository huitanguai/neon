// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "RewardItemInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API URewardItemInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    URewardItemInfoObject();
    virtual ~URewardItemInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::RewardItemInfo* Msg);
	// 获取CfgID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCfgID() const;

	// 设置CfgID字段的值
	UFUNCTION(BlueprintCallable)
	void SetCfgID(int32 Value);

	// 获取Count字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCount() const;

	// 设置Count字段的值
	UFUNCTION(BlueprintCallable)
	void SetCount(int32 Value);

	// 获取Durability字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetDurability() const;

	// 设置Durability字段的值
	UFUNCTION(BlueprintCallable)
	void SetDurability(int32 Value);

	// 获取InstanceID字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetInstanceID() const;

	// 设置InstanceID字段的值
	UFUNCTION(BlueprintCallable)
	void SetInstanceID(int64 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static URewardItemInfoObject* CreateFrom(URewardItemInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(URewardItemInfoObject* Dest) const;
		
	virtual PBMsg::RewardItemInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::RewardItemInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
