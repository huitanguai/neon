// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "TraceSettingInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UTraceSettingInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UTraceSettingInfoObject();
    virtual ~UTraceSettingInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::TraceSettingInfo* Msg);
	// 获取key字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getkey() const;

	// 设置key字段的值
	UFUNCTION(BlueprintCallable)
	void Setkey(int64 Value);

	UFUNCTION(BlueprintCallable)
	int32 Sizevalues();

	UFUNCTION(BlueprintCallable)
	bool Emptyvalues();

	UFUNCTION(BlueprintCallable)
	void Addvalues(int32 Value);

	UFUNCTION(BlueprintCallable)
	void Clearvalues();

	UFUNCTION(BlueprintCallable)
	int32 Getvalues(const int32 Index);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UTraceSettingInfoObject* CreateFrom(UTraceSettingInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UTraceSettingInfoObject* Dest) const;
		
	virtual PBMsg::TraceSettingInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::TraceSettingInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
