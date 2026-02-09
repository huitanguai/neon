#pragma once
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "NeonCommonUIData.generated.h"

USTRUCT(BlueprintType)
struct FNeonCommonUIData : public FTableRowBase
{
	GENERATED_BODY()
	/// Widget的名字
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName UIName{ NAME_None };
	
	/// Widget的栈容器ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "UI.Layer"))
	FGameplayTag LayerID;

	/// Widget蓝图资源
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftClassPtr<UUserWidget> WidgeClass;

	/// 渲染优先级(影响视觉显示优先级和输入捕获顺序)
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ZOrder{ 0 };
};
