// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "TalentInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTalentInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTalentInfoObject();
    virtual ~UTalentInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TalentInfo* Msg);
	// 获取TalentId字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetTalentId() const;

	// 设置TalentId字段的值
	UFUNCTION(BlueprintCallable)
	void SetTalentId(int32 Value);

	// 获取TalentLevel字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetTalentLevel() const;

	// 设置TalentLevel字段的值
	UFUNCTION(BlueprintCallable)
	void SetTalentLevel(int32 Value);

	// 获取TalentStatus字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetTalentStatus() const;

	// 设置TalentStatus字段的值
	UFUNCTION(BlueprintCallable)
	void SetTalentStatus(int32 Value);

	// 获取EnoughItemUpgrade字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetEnoughItemUpgrade() const;

	// 设置EnoughItemUpgrade字段的值
	UFUNCTION(BlueprintCallable)
	void SetEnoughItemUpgrade(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTalentInfoObject* CreateFrom(UTalentInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTalentInfoObject* Dest) const;
		
	virtual PBMsg::TalentInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TalentInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
