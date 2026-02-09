#if EDITOR

/**
 * 类名就是该拓展按钮插入的SectionName
 */
class ULevelEditorNavigation : UScriptEditorMenuExtension
{
	default ExtensionPoint = n"LevelEditor.MainMenu.Build";
    default MenuSectionHeader = FText::FromString("NavigationWorldPartition");  // NT, Editor
    default ExtensionOrder = EScriptEditorMenuExtensionOrder::Before;

	UFUNCTION(CallInEditor, DisplayName = "Build WorldPartition Paths", ToolTip = "Only builds world partition paths (all levels.)")
	void BuildWorldPartitionPaths()
	{
        NeonEditor::StartBuildWorldPartitionPaths();
	}
};

#endif