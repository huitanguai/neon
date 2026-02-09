#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "AI/NeonAISettings.h"
#include "NeonAISquadSettings.generated.h"

UCLASS(DisplayName = "AISquadSettings")
class UNeonAISquadSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAISquadSettings* Get()
	{
		return GetDefault<UNeonAISquadSettings>();
	}

	// Squad 模板数据注册表类型，运行时使用 SquadTemplateTag.GetTagName() 进行查表。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, config, Category = "Squad")
	FDataRegistryType RegistryType_SquadTemplate = FDataRegistryType(TEXT("AISquadTemplate"));
};
