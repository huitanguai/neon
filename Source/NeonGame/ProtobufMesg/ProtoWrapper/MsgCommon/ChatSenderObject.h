// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "ChatSenderObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UChatSenderObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UChatSenderObject();
    virtual ~UChatSenderObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::ChatSender* Msg);
	// 获取uid字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getuid() const;

	// 设置uid字段的值
	UFUNCTION(BlueprintCallable)
	void Setuid(int64 Value);

	// 获取name字段的值
	UFUNCTION(BlueprintCallable)
	FString Getname() const;

	// 设置name字段的值
	UFUNCTION(BlueprintCallable)
	void Setname(const FString& Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UChatSenderObject* CreateFrom(UChatSenderObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UChatSenderObject* Dest) const;
		
	virtual PBMsg::ChatSender* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::ChatSender* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
