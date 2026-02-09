// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/Define/UProtoETaskStatus.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskUnitInfoObject.h"

#include "TaskGroupInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTaskGroupInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTaskGroupInfoObject();
    virtual ~UTaskGroupInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TaskGroupInfo* Msg);
	// 获取config_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getconfig_id() const;

	// 设置config_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setconfig_id(int32 Value);

	// 获取status字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getstatus();

	// 设置status字段的值
	UFUNCTION(BlueprintCallable)
	void Setstatus(int32 Value);

	UFUNCTION(BlueprintCallable)
	int32 Sizetask_list();

	UFUNCTION(BlueprintCallable)
	bool Emptytask_list();

	UFUNCTION(BlueprintCallable)
	UTaskUnitInfoObject* Addtask_list();

	UFUNCTION(BlueprintCallable)
	void Cleartask_list();

	UFUNCTION(BlueprintCallable)
	UTaskUnitInfoObject* Gettask_list(int32 Index);

	// 获取round_num字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getround_num() const;

	// 设置round_num字段的值
	UFUNCTION(BlueprintCallable)
	void Setround_num(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTaskGroupInfoObject* CreateFrom(UTaskGroupInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTaskGroupInfoObject* Dest) const;
		
	virtual PBMsg::TaskGroupInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TaskGroupInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
