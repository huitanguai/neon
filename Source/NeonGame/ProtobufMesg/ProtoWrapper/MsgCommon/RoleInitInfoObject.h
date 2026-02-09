// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "RoleInitInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API URoleInitInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    URoleInitInfoObject();
    virtual ~URoleInitInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::RoleInitInfo* Msg);
	// 获取CharacterConfigID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCharacterConfigID() const;

	// 设置CharacterConfigID字段的值
	UFUNCTION(BlueprintCallable)
	void SetCharacterConfigID(int32 Value);

	// 获取NewbieMark字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetNewbieMark() const;

	// 设置NewbieMark字段的值
	UFUNCTION(BlueprintCallable)
	void SetNewbieMark(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static URoleInitInfoObject* CreateFrom(URoleInitInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(URoleInitInfoObject* Dest) const;
		
	virtual PBMsg::RoleInitInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::RoleInitInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
