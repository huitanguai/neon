#pragma once
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SGridPanel.h"

struct FLyraAbilityTagRelationship;
class ULyraAbilityTagRelationshipMapping;

//武器偏移编辑器工具控件
class NEONEDITOR_API SAbilityTagRelationshipMappingTool: public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAbilityTagRelationshipMappingTool) {}		
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
private:


	//DA资产
	TObjectPtr<ULyraAbilityTagRelationshipMapping> SelectedDA = nullptr;
	
	//表格
	TSharedPtr<SGridPanel> SlotGrid;


	//所有需要处理的标签，所有行标题
	TArray<FName> AllTagsRow;

	//无法激活的标签
	TArray<FName> AllBlockedTags;	
	
	//Action,所有要处理的标签
	TArray<FName> AllActionTags;

	
	//Status
	TArray<FName> AllStatusTags;

	//标签组
	TArray<FName> AllTagsGroup;

	//获取列表中的Tag
	void GetAllTagsRow();

	//重画表格
	void RebuildGrid();

	//全部关系状态
	TArray<int> AllStatus;

	//全部关系
	TArray<FLyraAbilityTagRelationship>* AllRelationships = nullptr;

	FReply OnButtonClicked(int32 row, int32 column);

	FText GetButtonText(int32 row, int32 column);

	FLinearColor GetButtonColor(int32 row, int32 column);

	FText GetCurrentDAName() const; 
	
};

enum class ButtonState : uint8
{
	Block,
	Cancel,
	Require,
	Blocked// 可以根据需要扩展更多状态
};


