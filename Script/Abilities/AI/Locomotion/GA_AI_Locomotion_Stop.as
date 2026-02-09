UCLASS(meta = (DisplayName = "AI Locomotion Stop", Category = "NeonAI|Ability|Locomotion"))
class UGA_AI_Locomotion_Stop : UVMM_GameplayAbility_AI_Locomotion_Stop
{
    default AbilityTags.AddTag(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Stop_Tag());

}