#include "NeonSkillWarningSign.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"


ANeonSkillWarningSign::ANeonSkillWarningSign()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	WidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("WidgetComp"));
	WidgetComp->SetupAttachment(RootComponent);
	WidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ANeonSkillWarningSign::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonSkillWarningSign::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonSkillWarningSign::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANeonSkillWarningSign::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, BeaconConfig);
	DOREPLIFETIME(ThisClass, CountDownDuration);
}

void ANeonSkillWarningSign::InitSignInfo(const FBeaconConfig& InBeaconConfig, const FVector& LastDropPoint)
{
	BeaconConfig = InBeaconConfig;
	SignPoint = LastDropPoint;
}