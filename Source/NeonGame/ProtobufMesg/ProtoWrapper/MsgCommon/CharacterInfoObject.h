// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "CharacterInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCharacterInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCharacterInfoObject();
    virtual ~UCharacterInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::CharacterInfo* Msg);
	// 获取CharacterId字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCharacterId() const;

	// 设置CharacterId字段的值
	UFUNCTION(BlueprintCallable)
	void SetCharacterId(int32 Value);

	UFUNCTION(BlueprintCallable)
	int32 SizeSkillIdList();

	UFUNCTION(BlueprintCallable)
	bool EmptySkillIdList();

	UFUNCTION(BlueprintCallable)
	void AddSkillIdList(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearSkillIdList();

	UFUNCTION(BlueprintCallable)
	int32 GetSkillIdList(const int32 Index);

	// 获取EquipedSkillId字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetEquipedSkillId() const;

	// 设置EquipedSkillId字段的值
	UFUNCTION(BlueprintCallable)
	void SetEquipedSkillId(int32 Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static UCharacterInfoObject* CreateFrom(UCharacterInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(UCharacterInfoObject* Dest) const;
		
	virtual PBMsg::CharacterInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::CharacterInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
