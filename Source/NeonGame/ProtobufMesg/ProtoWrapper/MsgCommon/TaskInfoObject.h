// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/Define/UProtoETaskStatus.h"

#include "TaskInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTaskInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTaskInfoObject();
    virtual ~UTaskInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TaskInfo* Msg);
	// 获取CfgID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCfgID() const;

	// 设置CfgID字段的值
	UFUNCTION(BlueprintCallable)
	void SetCfgID(int32 Value);

	// 获取Status字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetStatus();

	// 设置Status字段的值
	UFUNCTION(BlueprintCallable)
	void SetStatus(int32 Value);

	// 获取Progress字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetProgress() const;

	// 设置Progress字段的值
	UFUNCTION(BlueprintCallable)
	void SetProgress(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTaskInfoObject* CreateFrom(UTaskInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTaskInfoObject* Dest) const;
		
	virtual PBMsg::TaskInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TaskInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
