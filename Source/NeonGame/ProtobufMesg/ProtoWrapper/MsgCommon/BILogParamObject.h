// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "BILogParamObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UBILogParamObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UBILogParamObject();
    virtual ~UBILogParamObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::BILogParam* Msg);
	// 获取Key字段的值
	UFUNCTION(BlueprintCallable)
	FString GetKey() const;

	// 设置Key字段的值
	UFUNCTION(BlueprintCallable)
	void SetKey(const FString& Value);

	// 获取Value字段的值
	UFUNCTION(BlueprintCallable)
	FString GetValue() const;

	// 设置Value字段的值
	UFUNCTION(BlueprintCallable)
	void SetValue(const FString& Value);

	// 获取ValueType字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetValueType() const;

	// 设置ValueType字段的值
	UFUNCTION(BlueprintCallable)
	void SetValueType(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UBILogParamObject* CreateFrom(UBILogParamObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UBILogParamObject* Dest) const;
		
	virtual PBMsg::BILogParam* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::BILogParam* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
