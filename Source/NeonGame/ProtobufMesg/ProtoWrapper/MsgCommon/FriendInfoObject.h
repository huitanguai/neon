// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"

#include "FriendInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UFriendInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UFriendInfoObject();
    virtual ~UFriendInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::FriendInfo* Msg);
	// 获取RoleInfo字段的可修改对象
	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableRoleInfo();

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

	// 获取IsOnline字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetIsOnline() const;

	// 设置IsOnline字段的值
	UFUNCTION(BlueprintCallable)
	void SetIsOnline(int32 Value);

	// 获取MapId字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMapId() const;

	// 设置MapId字段的值
	UFUNCTION(BlueprintCallable)
	void SetMapId(int32 Value);

	// 获取CurMember字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCurMember() const;

	// 设置CurMember字段的值
	UFUNCTION(BlueprintCallable)
	void SetCurMember(int32 Value);

	// 获取MaxMember字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMaxMember() const;

	// 设置MaxMember字段的值
	UFUNCTION(BlueprintCallable)
	void SetMaxMember(int32 Value);

	// 获取SceneStatus字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetSceneStatus() const;

	// 设置SceneStatus字段的值
	UFUNCTION(BlueprintCallable)
	void SetSceneStatus(int32 Value);

	// 获取ScendStatus字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetScendStatus() const;

	// 设置ScendStatus字段的值
	UFUNCTION(BlueprintCallable)
	void SetScendStatus(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UFriendInfoObject* CreateFrom(UFriendInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UFriendInfoObject* Dest) const;
		
	virtual PBMsg::FriendInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::FriendInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
