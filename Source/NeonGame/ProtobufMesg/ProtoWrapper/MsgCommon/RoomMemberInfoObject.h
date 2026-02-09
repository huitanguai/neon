// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/InventoryItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/SlotItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskGroupInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskInfoObject.h"

#include "RoomMemberInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API URoomMemberInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    URoomMemberInfoObject();
    virtual ~URoomMemberInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::RoomMemberInfo* Msg);
	// 获取RoleInfo字段的可修改对象
	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableRoleInfo();

	// 获取ReadyStatus字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetReadyStatus() const;

	// 设置ReadyStatus字段的值
	UFUNCTION(BlueprintCallable)
	void SetReadyStatus(int32 Value);

	// 获取CharacterConfigID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCharacterConfigID() const;

	// 设置CharacterConfigID字段的值
	UFUNCTION(BlueprintCallable)
	void SetCharacterConfigID(int32 Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeSlotItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptySlotItemList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* AddSlotItemList();

	UFUNCTION(BlueprintCallable)
	void ClearSlotItemList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* GetSlotItemList(int32 Index);

	UFUNCTION(BlueprintCallable)
	int32 SizeBagItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyBagItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* AddBagItemList();

	UFUNCTION(BlueprintCallable)
	void ClearBagItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* GetBagItemList(int32 Index);

	// 获取ClientLogFullPath字段的值
	UFUNCTION(BlueprintCallable)
	FString GetClientLogFullPath() const;

	// 设置ClientLogFullPath字段的值
	UFUNCTION(BlueprintCallable)
	void SetClientLogFullPath(const FString& Value);

	// 获取EnterStatus字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetEnterStatus() const;

	// 设置EnterStatus字段的值
	UFUNCTION(BlueprintCallable)
	void SetEnterStatus(int32 Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeTaskInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyTaskInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* AddTaskInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearTaskInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* GetTaskInfoList(int32 Index);

	UFUNCTION(BlueprintCallable)
	int32 SizeTaskGroupInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyTaskGroupInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* AddTaskGroupInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearTaskGroupInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* GetTaskGroupInfoList(int32 Index);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static URoomMemberInfoObject* CreateFrom(URoomMemberInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(URoomMemberInfoObject* Dest) const;
		
	virtual PBMsg::RoomMemberInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::RoomMemberInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
