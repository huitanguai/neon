#include "NeonPlayerBeHurt.h"

#include "Character/CharacterComponent/NeonHeroUIComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

UNeonPlayerBeHurt::UNeonPlayerBeHurt(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

void UNeonPlayerBeHurt::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    
    const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
    if (!IsValid(GlobalSettings)) return;

    UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
    MessageListenerHandle = MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(FName("MessageTag.HUD.PlayerBeHurt")), this, &ThisClass::CameraPostProcessPlayerBeHurt);
}

void UNeonPlayerBeHurt::NativeDestruct()
{
    Super::NativeDestruct();
    
    UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
    MessageSubsystem.UnregisterListener(MessageListenerHandle);
}

void UNeonPlayerBeHurt::CameraPostProcessPlayerBeHurt(FGameplayTag Channel, const FHUDPlayerBeHurtMessage& Payload)
{
    PlayAnimationForDirection(Payload.Index);
}

void UNeonPlayerBeHurt::PlayAnimationForDirection(int32 DirectionIndex)
{
    UWidgetAnimation* AnimationToPlay = nullptr;

    switch (DirectionIndex)
    {
    case 0:
        AnimationToPlay = AnimLeft;
        break;
    case 1:
        AnimationToPlay = AnimRight;
        break;
    case 2:
        AnimationToPlay = AnimTop;
        break;
    case 3:
        AnimationToPlay = AnimBottom;
        break;
    default:
        return;
    }
    
    if (AnimationToPlay)
    {
        float Length = AnimationToPlay->GetEndTime() - AnimationToPlay->GetStartTime();
        float PlayRate = Length / Duration;
        PlayAnimation(AnimationToPlay, 0.0f, 1, EUMGSequencePlayMode::Forward, PlayRate, false);
    }
}