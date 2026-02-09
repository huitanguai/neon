// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "BattleRecordInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UBattleRecordInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UBattleRecordInfoObject();
    virtual ~UBattleRecordInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::BattleRecordInfo* Msg);
	// 获取start_time字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getstart_time() const;

	// 设置start_time字段的值
	UFUNCTION(BlueprintCallable)
	void Setstart_time(int64 Value);

	// 获取end_time字段的值
	UFUNCTION(BlueprintCallable)
	int64 Getend_time() const;

	// 设置end_time字段的值
	UFUNCTION(BlueprintCallable)
	void Setend_time(int64 Value);

	// 获取result字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getresult() const;

	// 设置result字段的值
	UFUNCTION(BlueprintCallable)
	void Setresult(int32 Value);

	// 获取character_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getcharacter_id() const;

	// 设置character_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setcharacter_id(int32 Value);

	// 获取map_id字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getmap_id() const;

	// 设置map_id字段的值
	UFUNCTION(BlueprintCallable)
	void Setmap_id(int32 Value);

	// 获取difficulty字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getdifficulty() const;

	// 设置difficulty字段的值
	UFUNCTION(BlueprintCallable)
	void Setdifficulty(int32 Value);

	// 获取obtain字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getobtain() const;

	// 设置obtain字段的值
	UFUNCTION(BlueprintCallable)
	void Setobtain(int32 Value);

	// 获取benefit字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getbenefit() const;

	// 设置benefit字段的值
	UFUNCTION(BlueprintCallable)
	void Setbenefit(int32 Value);

	// 获取level字段的值
	UFUNCTION(BlueprintCallable)
	int32 Getlevel() const;

	// 设置level字段的值
	UFUNCTION(BlueprintCallable)
	void Setlevel(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UBattleRecordInfoObject* CreateFrom(UBattleRecordInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UBattleRecordInfoObject* Dest) const;
		
	virtual PBMsg::BattleRecordInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::BattleRecordInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
