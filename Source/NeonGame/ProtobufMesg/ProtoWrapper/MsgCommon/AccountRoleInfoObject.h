// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "AccountRoleInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UAccountRoleInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UAccountRoleInfoObject();
    virtual ~UAccountRoleInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::AccountRoleInfo* Msg);
	// 获取PlayerUUID字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUUID() const;

	// 设置PlayerUUID字段的值
	UFUNCTION(BlueprintCallable)
	void SetPlayerUUID(int64 Value);

	// 获取PlayerName字段的值
	UFUNCTION(BlueprintCallable)
	FString GetPlayerName() const;

	// 设置PlayerName字段的值
	UFUNCTION(BlueprintCallable)
	void SetPlayerName(const FString& Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UAccountRoleInfoObject* CreateFrom(UAccountRoleInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UAccountRoleInfoObject* Dest) const;
		
	virtual PBMsg::AccountRoleInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::AccountRoleInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
