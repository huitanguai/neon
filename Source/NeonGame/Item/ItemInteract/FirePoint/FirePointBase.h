#pragma once

#include "Task/NeonTaskItemActorBase.h"
#include "Character/NeonDamageHandlerInterface.h"

#include "FirePointBase.generated.h"

UCLASS(Blueprintable)
class AFirePointBase : public ANeonTaskItemActorBase, public INeonDamageHandlerInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AFirePointBase();
#pragma region INeonDamageHandlerInterface
	// 受到伤害
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
#pragma endregion

	// 蓝图或脚本中可重载的伤害处理函数
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damage")
	FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext);

	// C++ 默认实现

};
