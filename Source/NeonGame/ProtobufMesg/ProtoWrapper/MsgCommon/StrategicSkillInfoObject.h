// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "StrategicSkillInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UStrategicSkillInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UStrategicSkillInfoObject();
    virtual ~UStrategicSkillInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::StrategicSkillInfo* Msg);
	// 获取skill_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getskill_id() const;

	// 设置skill_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setskill_id(int32 Value);

	// 获取skill_status字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getskill_status() const;

	// 设置skill_status字段的值
	UFUNCTION(BlueprintCallable)
	void Setskill_status(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UStrategicSkillInfoObject* CreateFrom(UStrategicSkillInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UStrategicSkillInfoObject* Dest) const;
		
	virtual PBMsg::StrategicSkillInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::StrategicSkillInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
