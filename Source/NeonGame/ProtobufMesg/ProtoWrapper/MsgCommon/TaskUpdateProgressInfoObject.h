// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "TaskUpdateProgressInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTaskUpdateProgressInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTaskUpdateProgressInfoObject();
    virtual ~UTaskUpdateProgressInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TaskUpdateProgressInfo* Msg);
	// 获取config_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getconfig_id() const;

	// 设置config_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setconfig_id(int32 Value);

	// 获取task_unit_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Gettask_unit_id() const;

	// 设置task_unit_id字段的值
	UFUNCTION(BlueprintCallable)
	void Settask_unit_id(int32 Value);

	// 获取progress字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getprogress() const;

	// 设置progress字段的值
	UFUNCTION(BlueprintCallable)
	void Setprogress(int32 Value);

	// 获取player_id字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getplayer_id() const;

	// 设置player_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setplayer_id(int64 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTaskUpdateProgressInfoObject* CreateFrom(UTaskUpdateProgressInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTaskUpdateProgressInfoObject* Dest) const;
		
	virtual PBMsg::TaskUpdateProgressInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TaskUpdateProgressInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
