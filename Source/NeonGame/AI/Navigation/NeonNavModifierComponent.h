#pragma once

#include "NavModifierComponent.h"
#include "Containers/Set.h"
#include "NeonNavModifierComponent.generated.h"

class UPrimitiveComponent;

UENUM(BlueprintType)
enum class ENeonNavModComponentFilterMode : uint8
{
	AllComponents,
	Whitelist,
	Blacklist,
	TagDriven
};

UCLASS(ClassGroup = (Navigation), meta = (BlueprintSpawnableComponent), hidecategories = (Activation), config = Engine, defaultconfig, MinimalAPI)
class UNeonNavModifierComponent : public UNavModifierComponent
{
	GENERATED_BODY()

	virtual void CalculateBounds() const override;

public:
	// 是否在计算导航边界时跳过检查是否对碰撞有影响
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bSkipCollisionCheckWhenCalcBounds : 1 = false;

	// 是否在计算导航边界时跳过检查是否对导航有影响
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bSkipCanAffectNavigationCheckWhenCalcBounds : 1 = true;

	// 控制哪些组件参与导航边界计算
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	ENeonNavModComponentFilterMode ComponentFilterMode = ENeonNavModComponentFilterMode::AllComponents;

	// 白名单组件（仅在 Whitelist/TagDriven 模式下生效）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation", meta = (EditCondition = "ComponentFilterMode==ENeonNavModComponentFilterMode::Whitelist || ComponentFilterMode==ENeonNavModComponentFilterMode::TagDriven"))
	TArray<TObjectPtr<UPrimitiveComponent>> IncludeComponents;

	// 黑名单组件（在所有模式下生效）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	TArray<TObjectPtr<UPrimitiveComponent>> ExcludeComponents;

	// 通过 Tag 控制包含/排除
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	FName IncludeComponentTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	FName ExcludeComponentTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	FName IncludeActorTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Navigation")
	FName ExcludeActorTag = NAME_None;

	// 运行时新增/移除白名单
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void AddRuntimeIncludedComponent(UPrimitiveComponent* Component);

	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void AddRuntimeExcludedComponent(UPrimitiveComponent* Component);

	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void ClearRuntimeComponentOverrides();

private:
	bool ShouldIncludeComponent(const UPrimitiveComponent* PrimComp, const AActor* Owner) const;

	// 运行时覆盖集合
	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<UPrimitiveComponent>> RuntimeIncludeComponents;

	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<UPrimitiveComponent>> RuntimeExcludeComponents;
};
