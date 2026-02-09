UCLASS(meta = (DisplayName = "AI Locomotion Emotion", Category = "NeonAI|Ability|Locomotion"))
class UGA_AI_Locomotion_Emotion : UVMM_GameplayAbility_AI_Locomotion_Emotion
{
    default AbilityTags.AddTag(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Emotion_Tag());

}