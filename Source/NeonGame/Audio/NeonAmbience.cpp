#include "NeonAmbience.h"

#include "Components/BoxComponent.h"
#include "AkComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "AkAudioEvent.h"

ANeonAmbience::ANeonAmbience()
{
	PrimaryActorTick.bCanEverTick = true;

	DefaultSceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = DefaultSceneRoot;

	ZoneBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneBox"));
	ZoneBox->SetupAttachment(RootComponent);

	Ak = CreateDefaultSubobject<UAkComponent>(TEXT("Ak"));
	Ak->SetupAttachment(RootComponent);
}

void ANeonAmbience::BeginPlay()
{
	Super::BeginPlay();
	
	TimeSinceLastUpdate = 0.0f;

	PlayerRef = UGameplayStatics::GetPlayerPawn(this, 0);

	// 初始开启空间化并播放声音
	if (Ak && Ak->AkAudioEvent)
	{
		Ak->SetRTPCValue(RTPC, 100.0f, 0, FString());
		Ak->PostAkEvent(Ak->AkAudioEvent);
	}
}

void ANeonAmbience::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(PlayerRef))
	{
		PlayerRef = UGameplayStatics::GetPlayerPawn(this, 0);

		if (!IsValid(PlayerRef))
		{
			return;
		}
	}

	// 限制更新频率
	TimeSinceLastUpdate += DeltaTime;
	if (TimeSinceLastUpdate < UpdateInterval)
	{
		return;
	}
	TimeSinceLastUpdate = 0.0f;

	bInsideZone = IsPlayerInsideZone();

#if WITH_EDITOR

	if (bDebugBoxInEditor) {
		DrawDebugBox(
			GetWorld(),
			ZoneBox->GetComponentLocation(),
			ZoneBox->GetScaledBoxExtent(),
			ZoneBox->GetComponentQuat(),
			bInsideZone ? FColor::Green : FColor::Red,
			false,
			UpdateInterval,
			0,
			3.0f
		);
	}

#endif
	
	if (!IsPlayerInsideUpdateRange())
	{
		return;
	}

	if (bInsideZone && Ak)
	{
		// 玩家在box内，调整RTPC使声源2D化，不再更新位置
		Ak->SetRTPCValue(RTPC, 0.0f, 500, FString());
		return;
	}
	else
	{
		Ak->SetRTPCValue(RTPC, 100.0f, 500, FString());
	}

	// 移动声源位置
	FVector ClosestPointOnBox;
	ZoneBox->GetClosestPointOnCollision(PlayerRef->GetActorLocation(), ClosestPointOnBox);
	Ak->SetWorldLocation(ClosestPointOnBox);

#if WITH_EDITOR

	if (bDebugSoundInEditor) {
		DrawDebugSphere(
			GetWorld(),
			ClosestPointOnBox,
			30.0f,
			4,
			FColor::Blue,
			false,
			UpdateInterval,
			0,
			4.0f
		);
	}

#endif
}

// 绕过Overlap计算玩家是否在box内
bool ANeonAmbience::IsPlayerInsideZone() const
{
	if (!ZoneBox || !IsValid(PlayerRef))
	{
		return false;
	}

	FVector PlayerLoc = PlayerRef->GetActorLocation();
	FTransform BoxTransform = ZoneBox->GetComponentTransform();
	FVector BoxExtent = ZoneBox->GetUnscaledBoxExtent();

	FVector LocalPoint = BoxTransform.InverseTransformPosition(PlayerLoc);

	bool bInX = FMath::Abs(LocalPoint.X) <= BoxExtent.X;
	bool bInY = FMath::Abs(LocalPoint.Y) <= BoxExtent.Y;
	bool bInZ = FMath::Abs(LocalPoint.Z) <= BoxExtent.Z;

	return bInX && bInY && bInZ;
}

// 如果玩家距离box足够远，则不更新声源位置
bool ANeonAmbience::IsPlayerInsideUpdateRange() const
{
	if (!IsValid(PlayerRef) || !Ak)
	{
		return false;
	}

	float DistSq = FVector::DistSquared(PlayerRef->GetActorLocation(), Ak->GetComponentLocation());

	return DistSq < FMath::Square(UpdateRange);
}