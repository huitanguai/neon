// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "ShopItemPurchaseRecordObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UShopItemPurchaseRecordObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UShopItemPurchaseRecordObject();
    virtual ~UShopItemPurchaseRecordObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::ShopItemPurchaseRecord* Msg);
	// 获取GoodsID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetGoodsID() const;

	// 设置GoodsID字段的值
	UFUNCTION(BlueprintCallable)
	void SetGoodsID(int32 Value);

	// 获取PurchaseCount字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetPurchaseCount() const;

	// 设置PurchaseCount字段的值
	UFUNCTION(BlueprintCallable)
	void SetPurchaseCount(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UShopItemPurchaseRecordObject* CreateFrom(UShopItemPurchaseRecordObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UShopItemPurchaseRecordObject* Dest) const;
		
	virtual PBMsg::ShopItemPurchaseRecord* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::ShopItemPurchaseRecord* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
