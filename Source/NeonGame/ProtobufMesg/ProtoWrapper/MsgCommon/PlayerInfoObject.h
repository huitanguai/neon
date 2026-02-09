// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "PlayerInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UPlayerInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UPlayerInfoObject();
    virtual ~UPlayerInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::PlayerInfo* Msg);
	// 获取PlayerUid字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUid() const;

	// 设置PlayerUid字段的值
	UFUNCTION(BlueprintCallable)
	void SetPlayerUid(int64 Value);

	// 获取PlayerName字段的值
	UFUNCTION(BlueprintCallable)
	FString GetPlayerName() const;

	// 设置PlayerName字段的值
	UFUNCTION(BlueprintCallable)
	void SetPlayerName(const FString& Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UPlayerInfoObject* CreateFrom(UPlayerInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UPlayerInfoObject* Dest) const;
		
	virtual PBMsg::PlayerInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::PlayerInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
