// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskGroupInfoObject.h"

#include "PlayerTaskGroupInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UPlayerTaskGroupInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UPlayerTaskGroupInfoObject();
    virtual ~UPlayerTaskGroupInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::PlayerTaskGroupInfo* Msg);
	// 获取ErrorCode字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	// 设置ErrorCode字段的值
	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// 获取task字段的可修改对象
	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* Mutabletask();

	// 获取player_id字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getplayer_id() const;

	// 设置player_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setplayer_id(int64 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UPlayerTaskGroupInfoObject* CreateFrom(UPlayerTaskGroupInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UPlayerTaskGroupInfoObject* Dest) const;
		
	virtual PBMsg::PlayerTaskGroupInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::PlayerTaskGroupInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
