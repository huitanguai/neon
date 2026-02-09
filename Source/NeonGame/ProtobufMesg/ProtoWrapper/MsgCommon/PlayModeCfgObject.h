// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "PlayModeCfgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UPlayModeCfgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UPlayModeCfgObject();
    virtual ~UPlayModeCfgObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::PlayModeCfg* Msg);
	// 获取ModeID字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetModeID() const;

	// 设置ModeID字段的值
	UFUNCTION(BlueprintCallable)
	void SetModeID(int32 Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeRelatedMapId();

	UFUNCTION(BlueprintCallable)
	bool EmptyRelatedMapId();

	UFUNCTION(BlueprintCallable)
	void AddRelatedMapId(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearRelatedMapId();

	UFUNCTION(BlueprintCallable)
	int32 GetRelatedMapId(const int32 Index);

	// 获取SelectMode字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetSelectMode() const;

	// 设置SelectMode字段的值
	UFUNCTION(BlueprintCallable)
	void SetSelectMode(int32 Value);

	// 获取IsShow字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetIsShow() const;

	// 设置IsShow字段的值
	UFUNCTION(BlueprintCallable)
	void SetIsShow(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UPlayModeCfgObject* CreateFrom(UPlayModeCfgObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UPlayModeCfgObject* Dest) const;
		
	virtual PBMsg::PlayModeCfg* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::PlayModeCfg* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
