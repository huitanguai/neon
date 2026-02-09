#if EDITOR

class ULevelToolsEditorMenuExtension : UScriptEditorMenuExtension
{
    // This is the same extension point used by UToolMenus::ExtendMenu
    // In this example, we extend the top menu of the main window:
    default ExtensionPoint = n"MainFrame.MainMenu";

    UFUNCTION(CallInEditor, Category = "关卡工具")
    void ShowLevelToolsWindow()
    {
        System::ExecuteConsoleCommand("r.LevelTools.LevelToolsWindow");
    }

};

#endif
