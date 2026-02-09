UCLASS(meta = (DisplayName = "AI Locomotion Moving", Category = "NeonAI|Ability|Locomotion"))
class UGA_AI_Locomotion_Moving : UVMM_GameplayAbility_AI_Locomotion_Moving
{
    default AbilityTags.AddTag(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Moving_Tag());

}