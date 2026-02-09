#pragma once
#include "AI/NeonAICommon.h"
#include "AI/NeonAISettings.h"
#include "MassEntityConfigAsset.h"
#include "MassRepresentationTypes.h"
#include "GameplayTagContainer.h"

#include "NeonMassAISettings.generated.h"

USTRUCT()
struct NEONGAME_API FNeonMassAIEntityTagConfig
{
	GENERATED_BODY()

	/** Parent tag used to match spawned AI types (MatchesTag). */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config)
	FGameplayTag Tag;

	/** Entity config to use when the tag matches. */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config, meta=(AllowedClasses="/Script/MassSpawner.MassEntityConfigAsset"))
	TSoftObjectPtr<UMassEntityConfigAsset> EntityConfig;
};

UCLASS(DisplayName="MassAISettings", Config=NeonAI, DefaultConfig)
class NEONGAME_API UNeonMassAISettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonMassAISettings* Get()
	{
		return GetDefault<UNeonMassAISettings>();
	}

public:
	/** Default entity layout used when spawning Mass agents for Neon AI. */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config, meta=(AllowedClasses="/Script/MassSpawner.MassEntityConfigAsset"))
	TSoftObjectPtr<UMassEntityConfigAsset> DefaultAIEntityConfig;

	/** Optional overrides mapped by AI tag, used before falling back to size or default. */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config)
	TArray<FNeonMassAIEntityTagConfig> TagEntityConfigs;

	/** Optional overrides mapped by monster size, used when no tag override exists. */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config)
	TMap<ENeonMonsterSizeType, TSoftObjectPtr<UMassEntityConfigAsset>> MonsterSizeEntityConfigs;

	/** LOD representation used for client-side rendering. */
	UPROPERTY(EditAnywhere, Category="Mass|Entity", Config)
	EMassRepresentationType ClientLODRepresentation[EMassLOD::Max] = { EMassRepresentationType::None, EMassRepresentationType::None, EMassRepresentationType::None, EMassRepresentationType::None };
};
