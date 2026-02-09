class USkillTipsWndData : UWndData
{
    FText TxtStr=FText();
    TSoftObjectPtr<UTexture2D> TexIcon = nullptr;
    FName UIResID = NAME_None;
    float32 DelayTime = 0;
}