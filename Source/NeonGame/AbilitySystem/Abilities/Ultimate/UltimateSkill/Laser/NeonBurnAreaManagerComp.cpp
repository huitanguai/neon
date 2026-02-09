#include "NeonBurnAreaManagerComp.h"


UNeonBurnAreaManagerComp::UNeonBurnAreaManagerComp()
{
	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonBurnAreaManagerComp::SetBurnAreaConfig(const FNeonSkillBurnConfig& InBurnConfig)
{
	BurnConfig = InBurnConfig;
}