// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "ShopItemPurchaseParamObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UShopItemPurchaseParamObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UShopItemPurchaseParamObject();
    virtual ~UShopItemPurchaseParamObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::ShopItemPurchaseParam* Msg);
	// 获取GoodsID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetGoodsID() const;

	// 设置GoodsID字段的值
	UFUNCTION(BlueprintCallable)
	void SetGoodsID(int32 Value);

	// 获取Count字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCount() const;

	// 设置Count字段的值
	UFUNCTION(BlueprintCallable)
	void SetCount(int32 Value);

	// 获取ShopID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetShopID() const;

	// 设置ShopID字段的值
	UFUNCTION(BlueprintCallable)
	void SetShopID(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UShopItemPurchaseParamObject* CreateFrom(UShopItemPurchaseParamObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UShopItemPurchaseParamObject* Dest) const;
		
	virtual PBMsg::ShopItemPurchaseParam* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::ShopItemPurchaseParam* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
