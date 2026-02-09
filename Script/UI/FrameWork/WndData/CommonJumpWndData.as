/**
 * 记录跳转数据，需要跳转功能的界面，数据类应该继承或直接设置成该类
 */

class UCommonJumpWndData : UWndData
{
    FName SourceViewName;
    bool bIsJump;
    int32 TabId;
    int32 SubTabId1;
    int32 SubTabId2;
    TArray<int32> IntParams;
    TArray<FString> StrParams;
}