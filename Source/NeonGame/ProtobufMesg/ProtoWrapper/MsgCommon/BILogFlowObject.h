// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/BILogParamObject.h"

#include "BILogFlowObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UBILogFlowObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UBILogFlowObject();
    virtual ~UBILogFlowObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::BILogFlow* Msg);
	// 获取LogFlowName字段的值
	UFUNCTION(BlueprintCallable)
	FString GetLogFlowName() const;

	// 设置LogFlowName字段的值
	UFUNCTION(BlueprintCallable)
	void SetLogFlowName(const FString& Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeParams();

	UFUNCTION(BlueprintCallable)
	bool EmptyParams();

	UFUNCTION(BlueprintCallable)
	UBILogParamObject* AddParams();

	UFUNCTION(BlueprintCallable)
	void ClearParams();

	UFUNCTION(BlueprintCallable)
	UBILogParamObject* GetParams(int32 Index);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UBILogFlowObject* CreateFrom(UBILogFlowObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UBILogFlowObject* Dest) const;
		
	virtual PBMsg::BILogFlow* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::BILogFlow* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
