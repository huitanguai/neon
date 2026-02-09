// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ChatSenderObject.h"

#include "ChatMsgDetailObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UChatMsgDetailObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UChatMsgDetailObject();
    virtual ~UChatMsgDetailObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::ChatMsgDetail* Msg);
	// 获取id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getid() const;

	// 设置id字段的值
	UFUNCTION(BlueprintCallable)
	void Setid(int32 Value);

	// 获取sender字段的可修改对象
	UFUNCTION(BlueprintCallable)
	UChatSenderObject* Mutablesender();

	// 获取chat_at字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getchat_at() const;

	// 设置chat_at字段的值
	UFUNCTION(BlueprintCallable)
	void Setchat_at(int32 Value);

	// 获取text字段的值
	UFUNCTION(BlueprintCallable)
	FString Gettext() const;

	// 设置text字段的值
	UFUNCTION(BlueprintCallable)
	void Settext(const FString& Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UChatMsgDetailObject* CreateFrom(UChatMsgDetailObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UChatMsgDetailObject* Dest) const;
		
	virtual PBMsg::ChatMsgDetail* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::ChatMsgDetail* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
