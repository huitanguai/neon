#include "AbilityTagRelationshipMappingTool.h"

#include "GameplayTagsManager.h"
#include "PropertyCustomizationHelpers.h"
#include "Components/VerticalBox.h"
#include "Engine/DataTable.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "AbilitySystem/LyraAbilityTagRelationshipMapping.h"
#include "Widgets/Layout/SSeparator.h"

#define LOCTEXT_NAMESPACE "AbilityTagRelationshipMappingTool"

void SAbilityTagRelationshipMappingTool::Construct(const FArguments& InArgs)
{

	
	ChildSlot
	[
		SNew(SVerticalBox)

		//标题
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			
			SNew(STextBlock)
			.Text(LOCTEXT("Title", "互斥表编辑器"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
			.Justification(ETextJustify::Center)
		]

		// 分隔线
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]


		//数据资产选择
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[

			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DataAssetLabel", "数据资产:"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]

			// DA选择器 - 增加最小宽度确保浏览按钮显示
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 15.0f, 0.0f)
			[
				SNew(SBox)
				.MinDesiredWidth(500.0f)  // 增加宽度确保按钮显示
				[
					SNew(SObjectPropertyEntryBox)
					.ObjectPath_Lambda([this]() -> FString {
						return SelectedDA ? SelectedDA->GetPathName() : FString();
					})
					.AllowedClass(ULyraAbilityTagRelationshipMapping::StaticClass())
					.OnObjectChanged_Lambda([this](const FAssetData& AssetData) {
						if (AssetData.IsValid())
						{
							SelectedDA = Cast<ULyraAbilityTagRelationshipMapping>(AssetData.GetAsset());
						}
						else
						{
							SelectedDA = nullptr;
						}
						
						// 更新编辑器控件

						RebuildGrid();
						
					})
					.AllowClear(true)
					.DisplayUseSelected(true)
					.DisplayBrowse(true)
					.EnableContentPicker(true)
				]
			]

			// 状态信息
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(5.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &SAbilityTagRelationshipMappingTool::GetCurrentDAName)
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 9))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
		]
		
		// 分隔线
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]


		//表格区域
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(5.0f)
		[

			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(5.0f)
			[
				SNew(SBox)
				.MinDesiredHeight(400.0f)
				[
					SNew(SBox)
					.MinDesiredWidth(2400.0f) 
					.MinDesiredHeight(1500.0f)  
					[
						SNew(SBorder)
						.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
						.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Panel"))
						.Padding(12.0f)
						[

							SNew(SVerticalBox)
							// 说明文字
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.0f, 0.0f, 0.0f, 15.0f)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("TableDescription", "AbilityTagsToBlock:打断  AbilityTagsToCancel:取消  ActivationRequiredTags:激活 ActivationBlockedTags:互斥"))
								.Font(FCoreStyle::GetDefaultFontStyle("Italic", 11))
								.ColorAndOpacity(FSlateColor::UseSubduedForeground())
								.Justification(ETextJustify::Center)
							]

							// 分隔线
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(0.0f, 0.0f, 0.0f, 15.0f)
							[
								SNew(SSeparator)
							]

							// 主要内容区域
							+ SVerticalBox::Slot()
							.FillHeight(1.0f)
							[
								SNew(SBorder)
								.BorderImage(FAppStyle::GetBrush("DetailsView.CategoryTop"))
								.Padding(5.0f)
								[
									SNew(SOverlay)

									+ SOverlay::Slot()
									[
										SNew(SBox)										
										[
											SNew(SScrollBox)
                                            .Orientation(Orient_Horizontal)
                                            .ScrollBarAlwaysVisible(true)
                                            +SScrollBox::Slot()
                                            [
                                                SNew(SScrollBox)
                                                .Orientation(Orient_Vertical)
                                                .ScrollBarAlwaysVisible(true)
                                                +SScrollBox::Slot()
                                                [
                                                    SAssignNew(SlotGrid, SGridPanel)
                                                ]
                                            ]
										]
									]
								]				
								
							]					
							
						]

					]
										
				]
			]
			

		]

		// 分隔线
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]
	];
	
	RebuildGrid();
}

void SAbilityTagRelationshipMappingTool::GetAllTagsRow()
{

	//DT_AbilityTags
	//UDataTable* AbilityTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(),
	//nullptr, TEXT("DataTable'/Game/Gameplay/DataTable/DT_AbilityTags.DT_AbilityTags'")));

	//DT_StatusTags
	//UDataTable* StatusTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(),
	//nullptr, TEXT("DataTable'/Game/Gameplay/DataTable/DT_StatusTags.DT_StatusTags'")));

	AllTagsRow.Empty();
	AllActionTags.Empty();
	AllStatusTags.Empty();

	
	ULyraAbilityTagRelationshipMapping* DataAsset = SelectedDA.Get();	
	TArray<FLyraAbilityTagRelationship> Relationships = DataAsset->GetAllRelationships();
		
	for (FLyraAbilityTagRelationship& Relationship : Relationships)
	{
		FGameplayTag tag = Relationship.AbilityTag;
		FName TagName = tag.GetTagName();

		AllTagsRow.Add(TagName);

		FGameplayTagContainer BlockedTagsContainer = Relationship.ActivationBlockedTags;
		TArray<FGameplayTag> BlockedTags;
		BlockedTagsContainer.GetGameplayTagArray(BlockedTags);

		for (FGameplayTag BlockedTag : BlockedTags)
		{

			FName BlockedTagName = BlockedTag.GetTagName();

			if (!AllActionTags.Contains(BlockedTagName))
			{

				AllActionTags.Add(BlockedTagName);
				
			}
		}
	}	

	AllStatus.Init(0,AllTagsRow.Num() * AllActionTags.Num());

	int Row = 0;
	for (FLyraAbilityTagRelationship& Relationship : Relationships)
	{
		FGameplayTagContainer BlockedTagsContainer = Relationship.ActivationBlockedTags;
		TArray<FGameplayTag> BlockedTags;
		BlockedTagsContainer.GetGameplayTagArray(BlockedTags);

		int32 Index;
		for (FGameplayTag BlockedTag : BlockedTags)
		{
			FName BlockedTagName = BlockedTag.GetTagName();
			
			if (AllActionTags.Find(BlockedTagName,Index))
			{
				AllStatus[Row * AllActionTags.Num() + Index] = 3;
			}
		}		
		
		Row++;
	}
}

void SAbilityTagRelationshipMappingTool::RebuildGrid()
{
	if (SlotGrid ==	nullptr)
		return;

	SlotGrid->ClearChildren();

	if (!SelectedDA)
		return;

	GetAllTagsRow();

	//所有列标题
	for (int32 RowIndex = 0; RowIndex < AllActionTags.Num(); RowIndex++)
	{

		//FText Title = FText::FromName(AllTagsRow[RowIndex]);
		FString NameString = AllActionTags[RowIndex].ToString();
		TArray<FString> Parts;
		NameString.ParseIntoArray(Parts, TEXT("."));
		FText Title = FText::FromString(Parts[Parts.Num()-1]);
		int32 TitleLen = Parts[Parts.Num()-1].Len();
		FString Group = NameString;
		Group.RemoveAt(NameString.Len() - TitleLen,TitleLen);
		
		//if (RowIndex % 6 == 2)
		//{
			SlotGrid->AddSlot(RowIndex+2, 0)
				.ColumnSpan(1)
				.Padding(0)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
					.Padding(2.0f)
					[
						SNew(SBox)
                        .WidthOverride(160.0f)
                        .HeightOverride(30.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(Group))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
							.Justification(ETextJustify::Center)
							.AutoWrapText(true)
							.MinDesiredWidth(0)
							.ToolTipText(FText::FromString(Group))
							.ColorAndOpacity(FLinearColor(1.0f, 0.9f, 0.5f, 1.0f))
						]
						.HAlign(HAlign_Center)  // 控件在容器中水平居中
						//.VAlign(VAlign_Center)  
						

					]
				];
						
		//}
		

		SlotGrid->AddSlot(RowIndex+2, 1)
			.ColumnSpan(1)
			.Padding(0)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
				.Padding(2.0f)
				[
					SNew(SBox)
					.WidthOverride(100.0f)
					.HeightOverride(30.0f)
					[
						SNew(STextBlock)
						.Text(Title)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
						//.MinDesiredWidth(0)
						.ToolTipText(Title)
						.Justification(ETextJustify::Center) 
						
					]				
					.HAlign(HAlign_Center)  // 控件在容器中水平居中
					.VAlign(VAlign_Center)  // 控件在容器中垂直居中
				]
			];
	}


	//所有行标题
	for (int32 RowIndex = 0; RowIndex < AllTagsRow.Num(); RowIndex++)
	{

		//FText Title = FText::FromName(AllTagsRow[RowIndex]);
		FString NameString = AllTagsRow[RowIndex].ToString();
		TArray<FString> Parts;
		NameString.ParseIntoArray(Parts, TEXT("."));
		FText Title = FText::FromString(Parts[Parts.Num()-1]);
		int32 TitleLen = Parts[Parts.Num()-1].Len();
		FString Group = NameString;
		Group.RemoveAt(NameString.Len() - TitleLen,TitleLen);
		

		
		
		SlotGrid->AddSlot(0,RowIndex+2)
			.RowSpan(2)
			.Padding(0)
			//.HAlign(HAlign_Center)
			//.VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
				//.Padding(2.0f)
				[
					SNew(SBox)
					.WidthOverride(200.0f)
					.HeightOverride(30.0f)					
					[
						SNew(STextBlock)
						.Text(FText::FromString(NameString))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)						
						//.MinDesiredWidth(0)
						.ToolTipText(FText::FromString(NameString))
						 
						
					]				
					.HAlign(HAlign_Center)  // 控件在容器中水平居中
					//.VAlign(VAlign_Center)  // 控件在容器中垂直居中
					.Padding(0.0f, 10.0f, 0.0f, 0.0f)
				]
			];
	}

	
	for (int32 RowIndex = 0; RowIndex < AllTagsRow.Num(); RowIndex++)
	{
		for (int32 ColIndex = 0; ColIndex < AllActionTags.Num(); ColIndex++)
		{
			//AllStatus[RowIndex * AllActionTags.Num() + ColIndex] = 0;
			
			SlotGrid->AddSlot(ColIndex + 2, RowIndex + 2)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.06f,0.06f,0.06f,1.0f))
				.Padding(1.0f)
				[
					SNew(SBox)
					.WidthOverride(100.0f)
					.HeightOverride(40.0f)
					[
						SNew(SOverlay)
						
						// 背景色层
						+ SOverlay::Slot()
						.HAlign(HAlign_Fill)
						.VAlign(VAlign_Fill)
						[
							SNew(SImage)
							.Image(FAppStyle::GetBrush("WhiteBrush"))
							.ColorAndOpacity(FLinearColor(0.08f, 0.08f, 0.08f, 1.0f))
						]
						
						// 内容层
						+ SOverlay::Slot()
						.Padding(8.0f)
						[
							SNew(SBox)
							.WidthOverride(80.0f)
							.HeightOverride(40.0f)
							[
								SNew(SButton)
								.ContentPadding(FMargin(8.0f, 4.0f))
								.OnClicked_Lambda([this,RowIndex,ColIndex]()
								{
									
									return OnButtonClicked(RowIndex,ColIndex);
								})
								.ButtonColorAndOpacity_Lambda([this,RowIndex,ColIndex](){
										return GetButtonColor(RowIndex,ColIndex);
										})
								//.ToolTipText(this, &SCyclicStateButton::GetTooltipText)
								[
									SNew(STextBlock)
										.Text_Lambda([this,RowIndex,ColIndex](){
										return GetButtonText(RowIndex,ColIndex);
										})
										.ColorAndOpacity_Lambda([this,RowIndex,ColIndex](){
										return GetButtonColor(RowIndex,ColIndex);
										})
										.Justification(ETextJustify::Center)
										.Font(FCoreStyle::Get().GetFontStyle("EmbossedText"))
								]
								
							]
						]
					]
				]
			];
		}
	}
	
}

FText SAbilityTagRelationshipMappingTool::GetCurrentDAName() const
{
	if (SelectedDA)
	{
		FString AssetName = SelectedDA->GetName();
		return FText::FromString(FString::Printf(TEXT("当前配置: %s"), *AssetName));
	}
	return LOCTEXT("NoSelection", "未选择配置");
}

FReply SAbilityTagRelationshipMappingTool::OnButtonClicked(int32 row, int32 column)
{

		
	int index = AllStatus[row * AllActionTags.Num() + column];

	if (SelectedDA)
	{
		ULyraAbilityTagRelationshipMapping* DataAsset = SelectedDA.Get();
		//DataAsset->MarkPackageDirty();
		TArray<FLyraAbilityTagRelationship> Relationships = DataAsset->GetAllRelationships();

		FLyraAbilityTagRelationship EditRelationship = Relationships[row];
		
		FGameplayTagContainer BlockedTagsContainer;
				

		FGameplayTag EditBlockedTag = FGameplayTag::RequestGameplayTag(AllActionTags[column]);
		
		
		FLyraAbilityTagRelationshipModification NullTagModification;
		FLyraAbilityTagRelationshipModification AddBlockedTagModification;

		if (index == 2)
		{
			AddBlockedTagModification.ModificationType = ETagModificationType::Add;
			BlockedTagsContainer = EditRelationship.ActivationBlockedTags;
			BlockedTagsContainer.AddTag(EditBlockedTag);
		}

		if (index == 3)
		{
			AddBlockedTagModification.ModificationType = ETagModificationType::Remove;
			BlockedTagsContainer.AddTag(EditBlockedTag);
		}
		
        
		AddBlockedTagModification.TagsToModify = BlockedTagsContainer;

		DataAsset->ModifyAbilityTagRelationshipsByType(EditRelationship.AbilityTag, AddBlockedTagModification,RelationshipType::ModifyActivationBlocked);        

		
	}
	
	index += 1;
	if (index > 3)
	{
		index = (index % 4);
	}
	AllStatus[row * AllActionTags.Num() + column] = index;

	return FReply::Handled();
}

FText SAbilityTagRelationshipMappingTool::GetButtonText(int32 row, int32 column)
{
	int index = AllStatus[row * AllActionTags.Num() + column];

	FText Title = FText::FromString("Null");
	switch (index)
	{
		case 0:
			Title = FText::FromString(TEXT("打断"));
			break;

		case 1:
			Title = FText::FromString(TEXT("取消"));
			break;

		case 2:
			Title = FText::FromString(TEXT("激活"));
			break;

		case 3:
			Title = FText::FromString(TEXT("互斥"));
			break;
					
	}

	return Title;
}

FLinearColor SAbilityTagRelationshipMappingTool::GetButtonColor(int32 row, int32 column)
{
	int index = AllStatus[row * AllActionTags.Num() + column];

	
	FLinearColor Color = FColor::White;
	switch (index)
	{
		case 0:
			Color = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);
			break;

		case 1:
			Color = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);
			break;

		case 2:
			Color = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);
			break;

		case 3:
			Color = FLinearColor(0.0f, 0.0f, 1.0f, 1.0f);
			break;
					
	}

	return Color;
}






