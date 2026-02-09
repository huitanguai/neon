#include "CoreMinimal.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/ConfigUtilities.h"
#include "Scalability.h"

static const FString NeonLobbyGlobalGroupName = TEXT("Global");

static int32 GLobbyLastOverallQualityLevel = Scalability::DefaultQualityLevel;

static int32 GetLobbyLastOverallQualityLevel(const Scalability::FQualityLevels& Levels)
{
	const int32 Overall = Levels.GetSingleQualityLevel(); //0...4 or -1(Custom)
	if (Overall != -1)
	{
		GLobbyLastOverallQualityLevel = Overall;
		return Overall;
	}
	if (GLobbyLastOverallQualityLevel >= 0 && GLobbyLastOverallQualityLevel <= 4)
	{
		return GLobbyLastOverallQualityLevel;
	}
	return Scalability::DefaultQualityLevel;
}

static TAutoConsoleVariable<int32> CVarNeonLobbyScalabilityEnable(
	TEXT("r.LobbyScalability.Enable"),
	0,
	TEXT("0:off, 1: apply Lobby.* scalability sections from GScalabilityIni"),
	ECVF_Default);

/**
* Support two types of formats
* 1.[Lobby.ShadowQuality@3] -> GroupName: ShadowQuality; Specific
* 2. [LobbyQuality@3]        -> GroupName: Global
*/
static bool ParseLobbySection(const FString& SectionName, FString& OutGroupName, int32& OutSectionLevel)
{
	FString Left;
	FString Right;
	
	// Global First
	if (SectionName.StartsWith(TEXT("LobbyQuality")))
	{
		if (!SectionName.Split(TEXT("@"), &Left, &Right))
		{
			return false;
		}
		OutGroupName = NeonLobbyGlobalGroupName;
	}
	// Specific Second
	else if (SectionName.StartsWith(TEXT("Lobby.")))
	{
		if (!SectionName.Split(TEXT("@"), &Left, &Right))
		{
			return false;
		}
		OutGroupName = Left.Mid(6);
	}
	else
	{
		return false;
	}

	if (Right.Equals(TEXT("Cine"), ESearchCase::IgnoreCase))
	{
		OutSectionLevel = 4;
		return true;
	}
	
	OutSectionLevel = FCString::Atoi(*Right);
	return true;
}

static int32 GetQualityLevelFromGroupName(const Scalability::FQualityLevels& Levels, const FString& GroupName)
{
	if (GroupName == NeonLobbyGlobalGroupName)
	{
		return GetLobbyLastOverallQualityLevel(Levels);
	}
	if (GroupName == TEXT("ViewDistanceQuality")) return Levels.ViewDistanceQuality;
	if (GroupName == TEXT("AntiAliasingQuality")) return Levels.AntiAliasingQuality;
	if (GroupName == TEXT("ShadowQuality")) return Levels.ShadowQuality;
	if (GroupName == TEXT("GlobalIlluminationQuality")) return Levels.GlobalIlluminationQuality;
	if (GroupName == TEXT("ReflectionQuality")) return Levels.ReflectionQuality;
	if (GroupName == TEXT("PostProcessQuality")) return Levels.PostProcessQuality;
	if (GroupName == TEXT("TextureQuality")) return Levels.TextureQuality;
	if (GroupName == TEXT("EffectsQuality")) return Levels.EffectsQuality;
	if (GroupName == TEXT("FoliageQuality")) return Levels.FoliageQuality;
	if (GroupName == TEXT("ShadingQuality")) return Levels.ShadingQuality;
	if (GroupName == TEXT("LandscapeQuality")) return Levels.LandscapeQuality;
	return INDEX_NONE;
}

static void ApplyLobbyScalabilitySections()
{
	if (!GConfig || GScalabilityIni.IsEmpty())
	{
		return;
	}

	const Scalability::FQualityLevels CurrentLevels = Scalability::GetQualityLevels();

	TArray<FString> SectionNames;
	GConfig->GetSectionNames(GScalabilityIni, SectionNames);

	auto ApplyMatchingSection = [&](const FString& SectionName, bool bProcessGlobalOnly)
	{
		FString GroupName;
		int32 SectionLevel = INDEX_NONE;
		if (!ParseLobbySection(SectionName, GroupName, SectionLevel))
		{
			return;
		}
		bool bIsGlobalOnly = (GroupName == NeonLobbyGlobalGroupName);
		if (bIsGlobalOnly != bProcessGlobalOnly)
		{
			return;
		}
		const int32 CurrentLevel = GetQualityLevelFromGroupName(CurrentLevels, GroupName);
		if (CurrentLevel == INDEX_NONE)
		{
			return;
		}
		if (SectionLevel ==CurrentLevel)
		{
			UE::ConfigUtilities::ApplyCVarSettingsFromIni(*SectionName, *GScalabilityIni, ECVF_SetByScalability);
		}
	};

	//First : Apply Global settings[LobbyQuality@X]
	for (const FString& SectionName : SectionNames)
	{
		ApplyMatchingSection(SectionName, true);
	}
	//Second : Apply Specific settings[Lobby.ShadowQuality@X]
	for (const FString& SectionName : SectionNames)
	{
		ApplyMatchingSection(SectionName, false);
	}
}

static void RestoreStandardScalabilitySections()
{
	Scalability::SetQualityLevels(Scalability::GetQualityLevels(), true);
}

static void OnNeonLobbyScalabilityEnable(IConsoleVariable* Var)
{
	const int32 Enable = Var ? Var->GetInt() : 0;
	if (Enable)
	{
		ApplyLobbyScalabilitySections();
	}
	else
	{
		RestoreStandardScalabilitySections();
	}
}

struct FNeonLobbyScalabilityEnableHook
{
	FNeonLobbyScalabilityEnableHook()
	{
		if (IConsoleVariable* Var = CVarNeonLobbyScalabilityEnable.AsVariable())
		{
			Var->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&OnNeonLobbyScalabilityEnable));
		}
	}
};

static FNeonLobbyScalabilityEnableHook GNeonLobbyScalabilityEnableHook;

