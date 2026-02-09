#include "Tools\AnimationEditingTool\WeaponOffsetOverlayTool\WeaponOffsetOverlayTool.h"


#include "CameraAnimationSequence.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "ICurveEditorBounds.h"
#include "ICurveEditorModule.h"
#include "Components/Widget.h"
#include "GameFramework/Character.h"
#include "Misc/MessageDialog.h"
#include "Widgets/Input/SButton.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Engine.h"
#include "Widgets/SViewport.h"
#include "GameFramework/PlayerController.h"
#include "NeonGame/Equipment/LyraEquipmentManagerComponent.h"
#include "Engine/GameViewportClient.h"
#include "NeonGame/RootMotion/VMM_AnimInstance.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "NeonGame/Weapons/LyraWeaponInstance.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SBox.h"
#include "IDetailsView.h"
#include "ISequencerModule.h"
#include "MovieScene.h"
#include "PropertyCustomizationHelpers.h"
#include "SCurveEditorPanel.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Character/LyraCharacter.h"
#include "Modules/ModuleManager.h"
#include "UObject/ConstructorHelpers.h"
#include "NeonGame/Item/ItemData.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "SequenceCameraShake.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Tree/SCurveEditorTree.h"


#define LOCTEXT_NAMESPACE "WeaponOffsetOverlayTool"

#define LOCTEXT_HOTFIX(InKey, InTextLiteral) FText::AsLocalizable_Advanced(TEXT(LOCTEXT_NAMESPACE), TEXT(InKey), TEXT(InTextLiteral))// Upgrade 5.7 LOCTEXT宏变化了FText::AsLocalizable_Advanced->FText::AsLocalizable_Advanced_LocText参数不适配


class UAssetEditorSubsystem;
class SCurveEditorPanel;
struct ICurveEditorBounds;

void SWeaponOffsetOverlayTool::Construct(const FArguments& InArgs)
{

	//载入可切换的武器列表
	LoadWeaponList();

	//开启编辑器编辑模式，让动画蓝图每帧更新武器偏移数据
	OpenAnimInstanceEditMode();

	//获取当前武器组件中使用的武器数据DA
	GetCurrentEquipmentStacks();


	//注册一个DetailsView面板
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	DetailsView = PropertyModule.CreateDetailView({});
	CameraDetailsView = PropertyModule.CreateDetailView({});

	//设置参数可见性，并不需要显示全部的参数
	DetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda(
		[](const FPropertyAndParent& PropertyAndParent)
		{
			//根据标签和名字去筛选需要显示的参数
			FString Category = PropertyAndParent.Property.GetMetaData("Category");
			FString PropertyName = PropertyAndParent.Property.GetName();			
			return  PropertyName.Contains("OverlayPose") || Category.Equals("Overlay")|| Category.Equals("Config") ;
		}
	));
	CameraDetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda(
		[](const FPropertyAndParent& PropertyAndParent)
		{
			//根据标签和名字去筛选需要显示的参数
			FString Category = PropertyAndParent.Property.GetMetaData("Category");
			FString PropertyName = PropertyAndParent.Property.GetName();			
			return  PropertyName.Contains("Camera") ;
		}
	));

	//显示参数
	DetailsView->SetObject(CurrentWeaponData);
	CameraDetailsView->SetObject(CurrentWeaponData);


	//枪感参数
	//float MyFireContinueShootMontageRate = 0.0f;
	float MyFireOnceShootGunMontageRate = 0.0f;
	
	//画UI
	ChildSlot
	
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT_HOTFIX("DataAssetLabel"+ CurrentWeaponData->GetPathName(), "武器列表:"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			]

			//创建一个下拉框，用于选择想要切换的武器
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&WeaponOptions)
				.OnGenerateWidget(this, &SWeaponOffsetOverlayTool::MakeWidgetForOption)
				.OnSelectionChanged(this, &SWeaponOffsetOverlayTool::OnSelectWeaponChange)
				.InitiallySelectedItem(WeaponOptions[SelectWeaponIndex])
				[
					SNew(STextBlock)
					.Text(this, &SWeaponOffsetOverlayTool::GetCurrentWeaponText)
					
				]
			]		
			
			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				//SNew(STextBlock)
				SAssignNew(WeaponDataTextBlock,STextBlock)
				.Text(LOCTEXT_HOTFIX("DataAssetLabel"+ CurrentWeaponData->GetPathName(), "武器数据资产:" + CurrentWeaponData->GetPathName()))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]

			
			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(SHyperlink)
				.Text(LOCTEXT("OpenInContentBrowser", "在资源浏览器中显示"))
				.HighlightColor(FLinearColor::Red)				
				.OnNavigate(FSimpleDelegate::CreateLambda([this]()				
				{
					if(CurrentWeaponData)
					{
						TArray<UObject*> Assets;
						Assets.Add(CurrentWeaponData);
						GEditor->SyncBrowserToObjects(Assets);
					}
				}))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)		
			[
			SNew(SButton) // 创建一个按钮
			.Text(LOCTEXT("Exectue", "切换武器")) // 设置按钮文本
			.ToolTipText(LOCTEXT("ChangeWeapon", "切换武器"))
			.OnClicked(this, &SWeaponOffsetOverlayTool::OnChangeWeaponClicked)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)		
			[
			SNew(SButton) // 创建一个按钮
			.Text(LOCTEXT("Refresh", "获取当前武器数据")) // 设置按钮文本
			.ToolTipText(LOCTEXT("RefreshWeaponData", "获取当前武器数据"))
			.OnClicked(this, &SWeaponOffsetOverlayTool::UpdateWeaponData)
			]
			
			//卷展栏1，枪感调整
			
			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("Transform Settings 1")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Shooting Settings", "枪感调整"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				.BodyContent() // 这里是卷展栏的主体内容
				[
					
					
					//SNew(SVerticalBox)
					SAssignNew(ShootSetting,SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						
						SNew(STextBlock)
						.Text(LOCTEXT("Shooting Settings", "枪感配置"))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
					]

					
					
				]
					
			]

			//卷展栏2，相机调整
			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("Transform Settings 2")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Camera Settings", "相机调整"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				.BodyContent() // 这里是卷展栏的主体内容
				[

					SNew(SBox)
					//.MinDesiredWidth(250.0f)
					.MinDesiredHeight(400.0f)
					[
						SAssignNew(CameraSetting,SVerticalBox)	                        
					]

						
				]
			]

			//卷展栏3，持枪姿势
			+ SVerticalBox::Slot()
			.AutoHeight()		
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("Shooting Settings")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("OverlayPose", "持枪姿势"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				.BodyContent() // 这里是卷展栏的主体内容
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					[
						DetailsView.ToSharedRef()
					]
				]
			]			
			

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)		
			[
			SNew(SButton) // 创建一个按钮
			.Text(LOCTEXT("Reset", "重置配置")) // 设置按钮文本
			.ToolTipText(LOCTEXT("resetWeaponData", "重置武器数据"))
			.OnClicked(this, &SWeaponOffsetOverlayTool::OnResetClicked)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)		
			[
			SNew(SButton) // 创建一个按钮
			.Text(LOCTEXT("Save", "保存配置")) // 设置按钮文本
			.ToolTipText(LOCTEXT("SaveWeaponData", "保存武器偏移数据"))
			.OnClicked(this, &SWeaponOffsetOverlayTool::OnSaveClicked)
			]
		]
		
	];


	RebuildShootPart();
	RebuildCameraPart();
}


void SWeaponOffsetOverlayTool::OpenAnimInstanceEditMode()
{

	//从当前窗口获取角色的动画蓝图，打开编辑器下偏移更新的设置
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;

	if (World)
	{ 
		APlayerController* PlayerController = World->GetFirstPlayerController();				
		MainCharacter = Cast<ACharacter>(PlayerController->GetPawn());		
		//QuickBarComponent = Cast<ULyraQuickBarComponent>(PlayerController->GetComponentByClass(ULyraQuickBarComponent::StaticClass()));
		
		
		USkeletalMeshComponent* Mesh = MainCharacter->GetMesh();
		UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(Mesh->GetAnimInstance());
		AnimInstance->bEditOverlayOffset = 1;
		
				
	}
	
}


void SWeaponOffsetOverlayTool::GetCurrentEquipmentStacks()
{

	//UWorld* World = GEngine->GetWorld();
	//UWorld* World = FSlateApplication::Get().GetGameViewport()->GetWorld();	
	//UWorld* World = GEngine ? GEngine->GetCurrentPlayWorld() : nullptr;
	//UWorld* World = GEngine->GameViewport->GetWorld();	
	//UWorld* World = GEngine->GetCurrentPlayWorld();	
	//UWorld* World  = UUnrealEditorSubsystem::GetEditorWorld();
	//UWorld* World =  GEditor->GetEditorWorldContext().World();
	
	//获取角色身上的武器组件管理器，拿到当前使用的武器DA
	if (MainCharacter)
	{
		
		
		EquipmentManagerComponent = MainCharacter->GetComponentByClass<ULyraEquipmentManagerComponent>();
		
		
		//ULyraEquipmentInstance* CurrentWeapon = EquipmentManagerComponent->GetActiveEquipment();		
		//ULyraEquipmentInstance* CurrentWeapon = EquipmentManagerComponent->GetFirstInstanceOfType(ULyraWeaponInstance::StaticClass());
		if (ULyraEquipmentInstance* CurrentWeapon = EquipmentManagerComponent->GetFirstInstanceOfType(ULyraWeaponInstance::StaticClass()))
		{
			ULyraWeaponInstance* CurrentWeaponInstance = Cast<ULyraWeaponInstance>(CurrentWeapon);
			if (CurrentWeaponInstance)
			{
				CurrentWeaponData = Cast<UNeonShootWeaponDataAsset>(CurrentWeaponInstance->GetWeaponData());
				if (CurrentWeaponData)
				{
					CurrentOverlayPoses = CurrentWeaponData->OverlayPoses;				
					
				}									
			}			
		}		
		
	}
		
}

void SWeaponOffsetOverlayTool::LoadWeaponList()
{

	
	//从武器表中读取全部武器
	WeaponTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(),
		NULL, TEXT("DataTable'/Game/Gameplay/DataTable/DT_InGame_Weapon.DT_InGame_Weapon'")));
	
	if (WeaponTable !=	nullptr)
	{
				
		WeaponList.Empty();
		WeaponOptions.Empty();
			
		TArray<FItemData*> Rows;
		WeaponTable->GetAllRows<FItemData>(TEXT("ContextString"), Rows);

		for (FItemData* DataTableRowInfo : Rows)
		{

			if (DataTableRowInfo->InventoryItemDefinition != nullptr)
			{
				WeaponList.Add(DataTableRowInfo);
				FString Option = DataTableRowInfo->Name + FString::FromInt(DataTableRowInfo->ItemID) ;
				WeaponOptions.Add(MakeShared<FString>(Option));
			}
			
		}	
		
		
	}
	
}


TSharedRef<SWidget> SWeaponOffsetOverlayTool::MakeWidgetForOption(TSharedPtr<FString> InOption)
{
	return SNew(STextBlock).Text(FText::FromString(*InOption));
}

void SWeaponOffsetOverlayTool::OnSelectWeaponChange(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo)
{
	
	SelectWeaponIndex = WeaponOptions.Find(NewSelection);
}

FText SWeaponOffsetOverlayTool::GetCurrentWeaponText() const
{
	TSharedPtr<FString> Select = WeaponOptions[SelectWeaponIndex];
	
	return FText::FromString(*Select);
}




FReply SWeaponOffsetOverlayTool::OnChangeWeaponClicked()
{
	
	if (WeaponTable != nullptr)
	{
		
		UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;

		if (World)
		{
			APlayerController* PlayerController = World->GetFirstPlayerController();
			MainCharacter = Cast<ACharacter>(PlayerController->GetPawn());	
			
			FString Cmd = TEXT("ChangeWeaponByID ") + FString::FromInt(WeaponList[SelectWeaponIndex]->ItemID);

			//使用命令行切换武器
			PlayerController->ConsoleCommand(Cmd,true);
		}			
				
	}

	GetCurrentEquipmentStacks();

	DetailsView->SetObject(CurrentWeaponData);
	CameraDetailsView->SetObject(CurrentWeaponData);

	if (WeaponDataTextBlock)
	{
		WeaponDataTextBlock->SetText(LOCTEXT_HOTFIX("DataAssetLabel"+ CurrentWeaponData->GetPathName(), "武器数据资产:" + CurrentWeaponData->GetPathName()));
		
	}	
	
	return FReply::Handled();
}

//更新当前武器资产
FReply SWeaponOffsetOverlayTool::UpdateWeaponData()
{

	OpenAnimInstanceEditMode();
	GetCurrentEquipmentStacks();

	DetailsView->SetObject(CurrentWeaponData);
	CameraDetailsView->SetObject(CurrentWeaponData);

	if (WeaponDataTextBlock)
	{
		WeaponDataTextBlock->SetText(LOCTEXT_HOTFIX("DataAssetLabel"+ CurrentWeaponData->GetPathName(), "武器数据资产:" + CurrentWeaponData->GetPathName()));
		
	}

	RebuildShootPart();
	RebuildCameraPart();

	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("RefreshWeaponData", "更新数据"));
	
	return FReply::Handled();
}

FReply SWeaponOffsetOverlayTool::OnResetClicked()
{

	if (CurrentWeaponData)
	{
		// 弹出确认对话框
		EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, 
			LOCTEXT("ResetConfirm", "是否重置武器偏移数据的修改"));
		
		if (Result == EAppReturnType::Yes)
		{
			UPackage* Package = CurrentWeaponData->GetPackage();
			UPackageTools::ReloadPackages({Package});

			GetCurrentEquipmentStacks();
			
			FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("ResetSuccess", "武器数据已重置！"));
		}
	}	

	return FReply::Handled();
}

FReply SWeaponOffsetOverlayTool::OnSaveClicked()
{
	GetCurrentEquipmentStacks();

	if (CurrentWeaponData)
	{
		CurrentWeaponData->MarkPackageDirty();

		UPackage* Package = CurrentWeaponData->GetPackage();
		UEditorLoadingAndSavingUtils::SavePackages({Package},false);
		
	}

	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("SaveWeaponData", "保存武器偏移数据"));

	return FReply::Handled();
}

TSharedRef<SVerticalBox> SWeaponOffsetOverlayTool::CreateFloatSlider(const FString& Title, const float MinValue, const float MaxValue, float& Parament)
{
	
	FText Titlename = FText::Format(
	LOCTEXT("SliderLabel", "{0}"),
	FText::FromString(Title)
	);
	
	return SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						SNew(SHorizontalBox) // 2. 在第一行中创建水平布局

						// 水平布局中的第一个按钮
						+ SHorizontalBox::Slot()
						.AutoWidth() // 按钮宽度自适应
						.Padding(FMargin(0.f, 0.f, 5.f, 0.f)) // 右间距5，与其他按钮分隔
						.HAlign(HAlign_Left)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(Titlename)
						]

						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(0.f, 0.f, 5.f, 0.f))
						[
							SNew(SSpinBox<float>)
							.Value_Lambda([this,&Parament]() -> float { 
								if (CurrentWeaponData)
									return Parament;						
								return 0.25f; 
							})  // 绑定到值
							.MinValue(MinValue)
							.MaxValue(MaxValue)
							.OnValueChanged_Lambda([this,&Parament](float NewValue) {
								if (CurrentWeaponData)
									Parament = NewValue;							
							})
							//.OnValueCommitted(this, &SMyWidget::OnValueCommitted)
						]

						+ SHorizontalBox::Slot()
						.FillWidth(6.0f)
						.Padding(FMargin(0.f, 0.f, 5.f, 0.f))
						[
							SNew(SSlider)
							// 核心参数：
							.Value_Lambda([this,&Parament]() -> float {
								if (CurrentWeaponData)
									return Parament;						
								return 0.25f; 
							}) // 设置初始值
							.MinValue(MinValue)  // 设置最小值
							.MaxValue(MaxValue)  // 设置最大值
							// 样式参数：
							.Orientation(Orient_Horizontal) // 方向：Horizontal 或 Vertical
							.IndentHandle(true) // 是否缩进滑块手柄（通常为true更好看）
							// 最重要的：值改变时的回调函数！
							//.OnValueChanged(this, &SMyWidget::OnSliderValueChanged)
							.OnValueChanged_Lambda([this,&Parament](float NewValue) {
								if (CurrentWeaponData)
									Parament = NewValue;
								//UE_LOG(LogTemp, Warning, TEXT("%f Lambda Slider Value: %f"),Parament, NewValue); 
							})
						]

						
					];

	
}

void SWeaponOffsetOverlayTool::RebuildShootPart()
{
	if (ShootSetting == nullptr)
		return;

	ShootSetting->ClearChildren();
	
	if (CurrentWeaponData)
	{
		// ShootSetting->AddSlot()
		// .Padding(5)
		// .AutoHeight()
		// [
		// 	CreateFloatSlider(TEXT("开火枪械动画速率"),0.0f,3.0f,CurrentWeaponData->FireOnceShootGunMontageRate)
		// ];
		//
		// ShootSetting->AddSlot()
		// .Padding(5)
		// .AutoHeight()
		// [
		// 	CreateFloatSlider(TEXT("单发开火动画速率"),0.0f,3.0f,CurrentWeaponData->FireOnceShootMontageRate)
		// ];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("单发开火动画权重"),0.0f,1.0f,CurrentWeaponData->FireOnceShootMontageWeight)
		];

		// ShootSetting->AddSlot()
		// .Padding(5)
		// .AutoHeight()
		// [
		// 	CreateFloatSlider(TEXT("连发开火动画速率"),0.0f,3.0f,CurrentWeaponData->FireContinueShootMontageRate)
		// ];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("连发开火动画权重"),0.0f,1.0f,CurrentWeaponData->FireContinueShootMontageWeight)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("连发开火动画权重和播放速率过度速率"),0.0f,20.0f,CurrentWeaponData->FireContinueShootMontageWeightLerpSpeed)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("开火动画end阶段衔接呼吸触发概率"),0.0f,1.0f,CurrentWeaponData->FireEndBreathHappenRate)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("开火动画end阶段衔接呼吸动画开始进度")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Start Fire End Breath Random Progress", "开火动画end阶段衔接呼吸动画开始进度"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				]
				.BodyContent()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("MinValue"),0.0f,20.0f,CurrentWeaponData->StartFireEndBreathRandomProgress.MinValue)
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("ManValue"),0.0f,20.0f,CurrentWeaponData->StartFireEndBreathRandomProgress.MaxValue)						
					]
				]
			
			
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("开火后坐力随机权重")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Shooting Settings", "开火后坐力随机权重"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				]
				.BodyContent()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("MinValue"),0.0f,1.0f,CurrentWeaponData->FireKickBackRandomWeight.MinValue)
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("ManValue"),0.0f,1.0f,CurrentWeaponData->FireKickBackRandomWeight.MaxValue)						
					]
				]
			
			
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("开枪枪口随机轨迹权重")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Fire Sway Random Weight", "开枪枪口随机轨迹权重"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				]
				.BodyContent()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("MinValue"),0.0f,1.0f,CurrentWeaponData->FireSwayRandomWeight.MinValue)
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("ManValue"),0.0f,1.0f,CurrentWeaponData->FireSwayRandomWeight.MaxValue)						
					]
				]
			
			
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("进入后坐力速率"),0.0f,5.0f,CurrentWeaponData->EnterKickBackRate)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("退出后坐力速率"),0.0f,5.0f,CurrentWeaponData->OutKickBackRate)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("开火枪口摆动速率"),0.0f,5.0f,CurrentWeaponData->FireSwayRate)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("后坐力步进"),0.0f,1.0f,CurrentWeaponData->FireKickBackStepAddWeight)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("后坐力回退"),0.0f,1.0f,CurrentWeaponData->FireKickBackStepOutWeight)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("单发到连发过度态kickback最大叠加时间"),0.0f,0.4f,CurrentWeaponData->SingleShootKickBackAddTime)
		];

		ShootSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			SNew(SExpandableArea) // 创建扩展区域
				.AreaTitle(FText::FromString("后坐力")) // 设置标题文本
				.InitiallyCollapsed(true) // 初始状态（true为折叠，false为展开）
				.HeaderContent() // 【可选】自定义复杂的标题区域内容
				[
					SNew(STextBlock)
					//.Text(FText::FromString("Advanced Transform"))
					.Text(LOCTEXT("Kickback Oscillation", "后坐力"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				]
				.BodyContent()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("后坐力开始震荡百分比"),0.0f,1.0f,CurrentWeaponData->OscillationStartPercent)
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("后坐力震荡速度"),0.0f,10.0f,CurrentWeaponData->OscillationSpeed)						
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("后坐力震荡范围"),0.0f,1.0f,CurrentWeaponData->MaxOscillationOffset)
					]
					+ SVerticalBox::Slot()
					.Padding(5)
					.AutoHeight()
					[
						CreateFloatSlider(TEXT("后坐力随机扰动强度"),0.0f,4.0f,CurrentWeaponData->OscillationSpeed)						
					]
				]
			
			
		];
		
	}
}


//获取相机动画的具体数值
					
/*UCameraShakeBase* CameraShakeData = Cast<UCameraShakeBase>(CurrentWeaponData->NeonSingleRecoilCameraShake->GetDefaultObject());
UCameraShakePattern* CameraShakePatternData = CameraShakeData->GetRootShakePattern();
USequenceCameraShakePattern* CameraShakeSequence = Cast<USequenceCameraShakePattern>(CameraShakePatternData);
TObjectPtr<UCameraAnimationSequence> CameraSequence =  CameraShakeSequence->Sequence;
UMovieScene* CameraMovieScene = CameraSequence->MovieScene;					

TArray<UMovieSceneSection*> CameraAllSections = CameraMovieScene->GetAllSections();

for (UMovieSceneSection* Section : CameraAllSections)
{
	if (UMovieScene3DTransformSection* FloatSection = Cast<UMovieScene3DTransformSection>(Section))
	{

		// 获取Channel Proxy
		FMovieSceneChannelProxy& ChannelProxy = FloatSection->GetChannelProxy();

		// 获取位置曲线 (X, Y, Z)
		FMovieSceneDoubleChannel* LocationX = ChannelProxy.GetChannel<FMovieSceneDoubleChannel>(0); // 通常索引0是LocationX
		FMovieSceneDoubleChannel* LocationY = ChannelProxy.GetChannel<FMovieSceneDoubleChannel>(1); // LocationY
		FMovieSceneDoubleChannel* LocationZ = ChannelProxy.GetChannel<FMovieSceneDoubleChannel>(2); // LocationZ

		// 获取曲线数据
		//FRichCurve& RichCurve = FloatSection->GetChannel().GetCurve();
		//FMovieSceneFloatChannel& Curve = FloatSection->GetChannel();							
		
		TArrayView<const FFrameNumber> KeyTimes = LocationX->GetTimes();
		TArrayView<const FMovieSceneDoubleValue> KeyValues = LocationX->GetValues();							

		// 处理关键帧数据
		for (int32 i = 0; i < KeyTimes.Num(); i++)
		{
			FFrameNumber Time = KeyTimes[i];
			FMovieSceneDoubleValue Value = KeyValues[i];

			UE_LOG(LogTemp, Warning, TEXT("Key %d - Frame: %d, Value: %f, Interp: %d"), 
				i, Time.Value, Value.Value, (int32)Value.InterpMode);
		}
		
	}
}*/

void SWeaponOffsetOverlayTool::RebuildCameraPart()
{
	if (CameraSetting == nullptr)
		return;

	CameraSetting->ClearChildren();
	
	if (CurrentWeaponData)
	{
		//单发开火相机震动
		UCameraShakeBase* CameraShakeData = Cast<UCameraShakeBase>(CurrentWeaponData->NeonSingleRecoilCameraShake->GetDefaultObject());
		if (CameraShakeData)
		{
			UCameraShakePattern* CameraShakePatternData = CameraShakeData->GetRootShakePattern();
            USequenceCameraShakePattern* CameraShakeSequence = Cast<USequenceCameraShakePattern>(CameraShakePatternData);
            TObjectPtr<UCameraAnimationSequence> NeonSingleRecoilCameraShakeSequence =  CameraShakeSequence->Sequence;	

			if (NeonSingleRecoilCameraShakeSequence)
			{
				CameraSetting->AddSlot()
                .Padding(5)
                .AutoHeight()
                [
                    CreateCameraSlider(TEXT("单发开火相机震动"),NeonSingleRecoilCameraShakeSequence)
                ];
			}
            
		}
		

		// 单发开火瞄准时相机震动
		CameraShakeData = Cast<UCameraShakeBase>(CurrentWeaponData->NeonSingleRecoilAimingCameraShake->GetDefaultObject());
		if (CameraShakeData)
		{
			UCameraShakePattern* CameraShakePatternData = CameraShakeData->GetRootShakePattern();
	        USequenceCameraShakePattern* CameraShakeSequence = Cast<USequenceCameraShakePattern>(CameraShakePatternData);
	        TObjectPtr<UCameraAnimationSequence> NeonSingleRecoilAimingCameraShakeSequence =  CameraShakeSequence->Sequence;

			if (NeonSingleRecoilAimingCameraShakeSequence)
			{
		        CameraSetting->AddSlot()
    	        .Padding(5)
    	        .AutoHeight()
    	        [
    	            CreateCameraSlider(TEXT("单发开火瞄准时相机震动"),NeonSingleRecoilAimingCameraShakeSequence)
    	        ];			
			}

		}
		


		//连发开火震动
		TArray<TSubclassOf<UCameraShakeBase>> CameraShakeDataArray = CurrentWeaponData->NeonMultiRecoilCameraShakes;
		//for (TSubclassOf<UCameraShakeBase> CameraShakeMeta : CameraShakeDataArray)
		for (int32 index = 0 ; index < CameraShakeDataArray.Num() ; index++)
		{
			TSubclassOf<UCameraShakeBase> CameraShakeMeta = CameraShakeDataArray[index];
			if (CameraShakeMeta)
			{
				UCameraShakeBase* CameraShakeDataMeta = Cast<UCameraShakeBase>(CameraShakeMeta->GetDefaultObject());
                UCameraShakePattern* CameraShakePatternDataMeta = CameraShakeDataMeta->GetRootShakePattern();
                USequenceCameraShakePattern* CameraShakeSequenceMeta = Cast<USequenceCameraShakePattern>(CameraShakePatternDataMeta);
                TObjectPtr<UCameraAnimationSequence> NeonMultiRecoilCameraShakesSequenceMeta =  CameraShakeSequenceMeta->Sequence;
    
                if (NeonMultiRecoilCameraShakesSequenceMeta)
                {
                	CameraSetting->AddSlot()
                    .Padding(5)
                    .AutoHeight()
                    [
                    	CreateCameraSlider(TEXT("连发开火时相机震动" + FString::FromInt(index + 1)),NeonMultiRecoilCameraShakesSequenceMeta)
                    ];			
                }
			}
			

		}

		//连发开火震动
		TArray<TSubclassOf<UCameraShakeBase>> AimCameraShakeDataArray = CurrentWeaponData->NeonMultiRecoilAimingCameraShakes;
		//for (TSubclassOf<UCameraShakeBase> CameraShakeMeta : CameraShakeDataArray)
		for (int32 index = 0 ; index < AimCameraShakeDataArray.Num() ; index++)
		{
			TSubclassOf<UCameraShakeBase> CameraShakeMeta = AimCameraShakeDataArray[index];
			if (CameraShakeMeta)
			{
				UCameraShakeBase* CameraShakeDataMeta = Cast<UCameraShakeBase>(CameraShakeMeta->GetDefaultObject());
    			UCameraShakePattern* CameraShakePatternDataMeta = CameraShakeDataMeta->GetRootShakePattern();
    			USequenceCameraShakePattern* CameraShakeSequenceMeta = Cast<USequenceCameraShakePattern>(CameraShakePatternDataMeta);
    			TObjectPtr<UCameraAnimationSequence> NeonMultiRecoilAimingCameraShakesSequenceMeta =  CameraShakeSequenceMeta->Sequence;
    
    			if (NeonMultiRecoilAimingCameraShakesSequenceMeta)
    			{
    				CameraSetting->AddSlot()
        			.Padding(5)
        			.AutoHeight()
        			[
        				CreateCameraSlider(TEXT("连发开火瞄准时相机震动" + FString::FromInt(index + 1)),NeonMultiRecoilAimingCameraShakesSequenceMeta)
        			];			
    			}			
			}


		}
		
		CameraSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("连发开火震动缩放"),0.0f,3.0f,CurrentWeaponData->MultiRecoilScale)
		];

		CameraSetting->AddSlot()
		.Padding(5)
		.AutoHeight()
		[
			CreateFloatSlider(TEXT("连发开火瞄准震动缩放"),0.0f,3.0f,CurrentWeaponData->MultiRecoilAimingScale)
		];
	}
}

TSharedRef<SVerticalBox> SWeaponOffsetOverlayTool::CreateCameraSlider(const FString& Title,  TObjectPtr<UCameraAnimationSequence> Parament)
{
	FText Titlename = FText::Format(
	LOCTEXT("SliderLabel", "{0}"),
	FText::FromString(Title)
	);

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(5)
		.AutoHeight()
		[

			//模块标题
			SNew(STextBlock)
			.Text(Titlename)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			.ColorAndOpacity(FLinearColor(0.1f, 0.1f, 0.9f))

			
		]

		+ SVerticalBox::Slot()
		.Padding(5)
		.AutoHeight()
		[
			SNew(SHorizontalBox) // 2. 在第一行中创建水平布局

			// 水平布局中的第一个按钮
			+ SHorizontalBox::Slot()
			.AutoWidth() // 按钮宽度自适应
			.Padding(FMargin(0.f, 0.f, 20.f, 0.f)) // 右间距5，与其他按钮分隔
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)							
				.Text(LOCTEXT_HOTFIX("DataAssetLabel"+ Parament->GetName(), "相机动画资产:" + Parament->GetName()))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]


			+ SHorizontalBox::Slot()
			.AutoWidth() // 按钮宽度自适应
			.Padding(FMargin(0.f, 0.f, 20.f, 0.f)) // 右间距5，与其他按钮分隔
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			[
				SNew(SHyperlink)
				.Text(LOCTEXT("OpenInContentBrowser", "在资源浏览器中显示"))
				.HighlightColor(FLinearColor::Red)				
				.OnNavigate(FSimpleDelegate::CreateLambda([Parament]()				
				{
					if(Parament)
					{
						TArray<UObject*> Assets;
						Assets.Add(Parament);
						GEditor->SyncBrowserToObjects(Assets);								
					}
				}))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth() // 按钮宽度自适应
			.Padding(FMargin(0.f, 0.f, 20.f, 0.f)) // 右间距5，与其他按钮分隔
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			[
				SNew(SButton) // 创建一个按钮
				.Text(LOCTEXT("modify", "编辑曲线")) // 设置按钮文本
				.ToolTipText(LOCTEXT("Modify Curve", "编辑曲线"))
				.OnClicked_Lambda([this,Parament]()->FReply
				{
					return OnOpenAssetClicked(Parament);
				})
			]		
		
		];
}

FReply SWeaponOffsetOverlayTool::OnOpenAssetClicked(UObject* Asset)
{

	GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Asset);

	return FReply::Handled();
}





