// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"

#include "FriendApplyInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UFriendApplyInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UFriendApplyInfoObject();
    virtual ~UFriendApplyInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::FriendApplyInfo* Msg);
	// 获取ApplyRoleInfo字段的可修改对象
	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableApplyRoleInfo();

	// 获取Level字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetLevel() const;

	// 设置Level字段的值
	UFUNCTION(BlueprintCallable)
	void SetLevel(int32 Value);

	// 获取AvatarUri字段的值
	UFUNCTION(BlueprintCallable)
	FString GetAvatarUri() const;

	// 设置AvatarUri字段的值
	UFUNCTION(BlueprintCallable)
	void SetAvatarUri(const FString& Value);

	// 获取Sex字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetSex() const;

	// 设置Sex字段的值
	UFUNCTION(BlueprintCallable)
	void SetSex(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UFriendApplyInfoObject* CreateFrom(UFriendApplyInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UFriendApplyInfoObject* Dest) const;
		
	virtual PBMsg::FriendApplyInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::FriendApplyInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
