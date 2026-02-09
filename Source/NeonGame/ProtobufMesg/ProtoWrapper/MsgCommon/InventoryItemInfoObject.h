// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "InventoryItemInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UInventoryItemInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UInventoryItemInfoObject();
    virtual ~UInventoryItemInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::InventoryItemInfo* Msg);
	// 获取ItemInstanceID字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetItemInstanceID() const;

	// 设置ItemInstanceID字段的值
	UFUNCTION(BlueprintCallable)
	void SetItemInstanceID(int64 Value);

	// 获取ItemCfgID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetItemCfgID() const;

	// 设置ItemCfgID字段的值
	UFUNCTION(BlueprintCallable)
	void SetItemCfgID(int32 Value);

	// 获取ItemNum字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetItemNum() const;

	// 设置ItemNum字段的值
	UFUNCTION(BlueprintCallable)
	void SetItemNum(int32 Value);

	// 获取Position字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetPosition() const;

	// 设置Position字段的值
	UFUNCTION(BlueprintCallable)
	void SetPosition(int32 Value);

	// 获取Equipped字段的值
	UFUNCTION(BlueprintCallable)
	bool GetEquipped() const;

	// 设置Equipped字段的值
	UFUNCTION(BlueprintCallable)
	void SetEquipped(bool Value);

	// 获取Durability字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetDurability() const;

	// 设置Durability字段的值
	UFUNCTION(BlueprintCallable)
	void SetDurability(int32 Value);

	// 获取MaxDurability字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMaxDurability() const;

	// 设置MaxDurability字段的值
	UFUNCTION(BlueprintCallable)
	void SetMaxDurability(int32 Value);

	// 获取RepairCount字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetRepairCount() const;

	// 设置RepairCount字段的值
	UFUNCTION(BlueprintCallable)
	void SetRepairCount(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UInventoryItemInfoObject* CreateFrom(UInventoryItemInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UInventoryItemInfoObject* Dest) const;
		
	virtual PBMsg::InventoryItemInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::InventoryItemInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
