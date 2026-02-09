// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/Define/UProtoETaskStatus.h"

#include "TaskUnitInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTaskUnitInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTaskUnitInfoObject();
    virtual ~UTaskUnitInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TaskUnitInfo* Msg);
	// 获取config_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getconfig_id() const;

	// 设置config_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setconfig_id(int32 Value);

	// 获取progress字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getprogress() const;

	// 设置progress字段的值
	UFUNCTION(BlueprintCallable)
	void Setprogress(int32 Value);

	// 获取status字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getstatus();

	// 设置status字段的值
	UFUNCTION(BlueprintCallable)
	void Setstatus(int32 Value);

	// 获取round_num字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getround_num() const;

	// 设置round_num字段的值
	UFUNCTION(BlueprintCallable)
	void Setround_num(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTaskUnitInfoObject* CreateFrom(UTaskUnitInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTaskUnitInfoObject* Dest) const;
		
	virtual PBMsg::TaskUnitInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TaskUnitInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
