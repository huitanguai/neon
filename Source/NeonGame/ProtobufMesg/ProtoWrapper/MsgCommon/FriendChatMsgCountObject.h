// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "FriendChatMsgCountObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UFriendChatMsgCountObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UFriendChatMsgCountObject();
    virtual ~UFriendChatMsgCountObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::FriendChatMsgCount* Msg);
	// 获取friend_uid字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	// 设置friend_uid字段的值
	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// 获取count字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getcount() const;

	// 设置count字段的值
	UFUNCTION(BlueprintCallable)
	void Setcount(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UFriendChatMsgCountObject* CreateFrom(UFriendChatMsgCountObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UFriendChatMsgCountObject* Dest) const;
		
	virtual PBMsg::FriendChatMsgCount* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::FriendChatMsgCount* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
