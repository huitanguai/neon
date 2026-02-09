#include "Tools/WeaponAssetGeneratorTool/WeaponAssetGeneratorTool.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "AssetToolsModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "IDetailsView.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyEditorModule.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "NeonGame/Equipment/LyraEquipmentDefinition.h"
#include "NeonGame/Inventory/LyraInventoryItemDefinition.h"
#include "NeonGame/Weapons/NeonShootWeaponDataAsset.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/MessageDialog.h"
#include "UObject/SavePackage.h"
#include "Factories/BlueprintFactory.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Item/ItemData.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Weapons/InventoryFragment_ReticleConfig.h"
#include "Weapons/NeonEquipmentShowActor.h"


#define LOCTEXT_NAMESPACE "WeaponAssetGeneratorTool"

void SWeaponAssetGeneratorTool::Construct(const FArguments& InArgs)
{
	// 初始化武器类型选项
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("Rifle")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("Pistol")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("Shotgun")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("LMG")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("other")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("Sniper")));
	WeaponTypeOptions.Add(MakeShared<FString>(TEXT("Skill")));
	SelectedWeaponType = WeaponTypeOptions[0];

	// 创建详细信息面板
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	DetailsView = PropertyModule.CreateDetailView(FDetailsViewArgs());

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("WeaponTypeLabel", "武器类型:"))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5.0f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&WeaponTypeOptions)
				.OnGenerateWidget(this, &SWeaponAssetGeneratorTool::MakeWeaponTypeWidget)
				.OnSelectionChanged(this, &SWeaponAssetGeneratorTool::OnWeaponTypeSelected)
				.InitiallySelectedItem(SelectedWeaponType)
				[
					SNew(STextBlock)
					.Text(this, &SWeaponAssetGeneratorTool::GetSelectedWeaponTypeText)
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("WeaponDataIdLabel", "武器ID:"))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(5.0f)
			[
				SAssignNew(WeaponDataIdTextBox, SEditableTextBox)
				.HintText(LOCTEXT("WeaponDataIdHint", "输入武器ID，如2001, 将填充到DT_ItemList"))
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("WeaponIdLabel", "武器编号:"))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(5.0f)
			[
				SAssignNew(WeaponIdTextBox, SEditableTextBox)
				.HintText(LOCTEXT("WeaponIdHint", "输入武器编号，如W001"))
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			SNew(SButton)
			.Text(LOCTEXT("GenerateButton", "生成武器配置文件"))
			.OnClicked(this, &SWeaponAssetGeneratorTool::OnGenerateClicked)
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(5.0f)
		[
			DetailsView.ToSharedRef()
		]
	];
}

FReply SWeaponAssetGeneratorTool::OnGenerateClicked()
{
	if (!WeaponIdTextBox || WeaponIdTextBox->GetText().IsEmpty())
	{
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("EmptyWeaponIdError", "请输入武器ID!"));
		return FReply::Handled();
	}

	// 创建并显示骨骼网格体选择窗口
	TSharedRef<SSkeletalMeshPickerWindow> PickerWindow = SNew(SSkeletalMeshPickerWindow);
	FSlateApplication::Get().AddModalWindow(PickerWindow, SharedThis(this));

	USkeletalMesh* SelectedMesh = PickerWindow->GetSelectedMesh();
	if (!SelectedMesh)
	{
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("NoSkeletalMeshSelected", "请选择一个骨骼网格体!"));
		return FReply::Handled();
	}

	// 继续处理资产生成...
	FString WeaponType = *SelectedWeaponType;
	FString WeaponId = WeaponIdTextBox->GetText().ToString();
	FString BasePath = FString(TEXT("/Game/Gameplay/Weapons/")) + WeaponType + TEXT("/") + WeaponId;

	// 创建文件夹结构
	if (!CreateFolderStructure(BasePath, WeaponType, WeaponId))
	{
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("FolderCreationError", "文件夹创建失败!"));
		return FReply::Handled();
	}

	// 创建所有必要的资产
	FString AssetPrefix = WeaponType + TEXT("_") + WeaponId;

	// 1. 创建ID资产 (ULyraInventoryItemDefinition)
	ULyraInventoryItemDefinition* ID = CreateAsset<ULyraInventoryItemDefinition>(BasePath, TEXT("ID_") + AssetPrefix);

	// 2. 创建WID资产 (ULyraEquipmentDefinition)
	ULyraEquipmentDefinition* WID = CreateAsset<ULyraEquipmentDefinition>(BasePath, TEXT("WID_") + AssetPrefix);

	// 3. 创建动画蓝图 (UAnimInstance)
	// CreateAsset<UAnimInstance>(BasePath, TEXT("ABP_") + AssetPrefix);

	// 4. 创建显示Actor蓝图
	UBlueprint* ShowActorBP = CreateBlueprintAsset(BasePath,
	                                               TEXT("BP_") + WeaponType + TEXT("_ShowActor_") + WeaponId,
	                                               TEXT("/Game/Gameplay/Weapons/BP_Neon_ShootWeaponShowActor_Base"));
	if (ShowActorBP)
	{
		// 获取蓝图的默认对象
		ANeonEquipmentShowActor* CDO = Cast<ANeonEquipmentShowActor>(ShowActorBP->GeneratedClass->GetDefaultObject());
		if (CDO)
		{
			if (CDO->ShowSkeletalMesh)
			{
				// 不会走到这里
				CDO->ShowSkeletalMesh->SetSkeletalMesh(SelectedMesh);
				ShowActorBP->Modify();
				CDO->Modify();
			}
			else
			{
				CDO->ShowSkeletalMesh = NewObject<USkeletalMeshComponent>(CDO, TEXT("ShowSkeletalMesh"));
				CDO->ShowSkeletalMesh->SetSkeletalMesh(SelectedMesh);
				ShowActorBP->Modify();
				CDO->Modify();
			}
			CDO->Modify();

			// 标记包为脏
			UPackage* Package = ShowActorBP->GetPackage();
			if (Package)
			{
				Package->MarkPackageDirty();

				// 保存包
				FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
				FSavePackageArgs SaveArgs;
				SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
				UPackage::SavePackage(Package, ShowActorBP, *PackageFileName, SaveArgs);
			}
		}
	}

	// 5. 创建拾取Actor蓝图
	UBlueprint* PickupBP = CreateBlueprintAsset(BasePath,
	                                            TEXT("BP_ItemIPickup_Weapon_") + AssetPrefix,
	                                            TEXT("/Game/Gameplay/Item/BP_ItemIPickup_Weapon"));

	// 6. 创建武器实例蓝图
	UBlueprint* WeaponInstanceBP = CreateBlueprintAsset(BasePath,
	                                                    TEXT("BP_ShootWeaponInstance_") + AssetPrefix,
	                                                    TEXT("/Game/Gameplay/Weapons/BP_Neon_ShootWeaponInstance"));

	// 7. 创建武器数据资产 (UNeonShootWeaponDataAsset)
	UNeonShootWeaponDataAsset* WeaponDA = CreateAsset<UNeonShootWeaponDataAsset>(BasePath, TEXT("DA_") + AssetPrefix);

	if (WID)
	{
		FLyraEquipmentActorToSpawn ShowActorConfig;
		ShowActorConfig.ActorToSpawn = ShowActorBP->GeneratedClass;
		WID->Modify();
		WID->InstanceType = WeaponInstanceBP->GeneratedClass;
		WID->ActorsToSpawn.Add(ShowActorConfig);

		FString AbilitySetPath = FString::Printf(TEXT("/Game/Gameplay/Weapons/%s/DA_AbilitySet_%s"), *WeaponType, *WeaponType);
		ULyraAbilitySet* AbilitySet = Cast<ULyraAbilitySet>(StaticLoadObject(ULyraAbilitySet::StaticClass(), nullptr, *AbilitySetPath));

		if (AbilitySet)
		{
			WID->AbilitySetsToGrant.Empty();
			WID->AbilitySetsToGrant.Add(AbilitySet);
		}

		if (UPackage* Package = WID->GetPackage())
		{
			Package->MarkPackageDirty();
			FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
			FSavePackageArgs SaveArgs;
			SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			UPackage::SavePackage(Package, WID, *PackageFileName, SaveArgs);
		}
	}

	// 将数据资产设置到武器实例蓝图中
	if (WeaponInstanceBP && WeaponDA)
	{
		// 获取武器实例蓝图的默认对象
		if (UObject* DefaultObject = WeaponInstanceBP->GeneratedClass->GetDefaultObject())
		{
			// 获取属性
			FProperty* NeonWeaponDataProperty = FindFProperty<FProperty>(WeaponInstanceBP->GeneratedClass, TEXT("NeonWeaponData"));
			if (NeonWeaponDataProperty)
			{
				// 设置数据资产
				void* PropertyAddress = NeonWeaponDataProperty->ContainerPtrToValuePtr<void>(DefaultObject);
				FObjectProperty* ObjectProperty = CastField<FObjectProperty>(NeonWeaponDataProperty);
				if (ObjectProperty)
				{
					ObjectProperty->SetObjectPropertyValue(PropertyAddress, WeaponDA);

					// 标记对象为已修改
					DefaultObject->Modify();

					// 标记包为脏并保存
					UPackage* Package = WeaponInstanceBP->GetPackage();
					if (Package)
					{
						Package->MarkPackageDirty();
						FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
						FSavePackageArgs SaveArgs;
						SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
						UPackage::SavePackage(Package, WeaponInstanceBP, *PackageFileName, SaveArgs);
					}
				}
			}
		}
	}

	if (ID)
	{
		// 标记为可以修改
		ID->Modify();

		// 创建并配置 EquippableItem Fragment
		UInventoryFragment_EquippableItem* EquippableFragment = NewObject<UInventoryFragment_EquippableItem>(ID);
		EquippableFragment->EquipmentDefinition = WID->GetClass(); // 设置之前创建的 WID

		// 创建并配置 SetStats Fragment
		UInventoryFragment_SetStats* StatsFragment = NewObject<UInventoryFragment_SetStats>(ID);
		// 设置初始状态，可以根据武器类型设置不同的默认值
		TMap<FGameplayTag, int32> DefaultStats;

		DefaultStats.Add(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Weapon.MagazineSize")), 45);
		DefaultStats.Add(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Weapon.MagazineAmmo")), 45);
		DefaultStats.Add(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Weapon.SpareAmmo")), 90);
		DefaultStats.Add(FGameplayTag::RequestGameplayTag(TEXT("Lyra.ShooterGame.Weapon.MaxCarryAmmo")), 240);
		StatsFragment->InitialItemStats = DefaultStats;


		UInventoryFragment_ReticleConfig* ReticleFragment = NewObject<UInventoryFragment_ReticleConfig>(ID);

		ID->Fragments.Empty();
		ID->Fragments.Add(EquippableFragment);
		ID->Fragments.Add(StatsFragment);
		ID->Fragments.Add(ReticleFragment);

		ID->QuickBarSlotIndex = 0; // 或其他适当的值

		UPackage* Package = ID->GetPackage();
		if (Package)
		{
			Package->MarkPackageDirty();
			FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
			FSavePackageArgs SaveArgs;
			SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			UPackage::SavePackage(Package, ID, *PackageFileName, SaveArgs);
		}
	}
	int32 WeaponDataId = -1;
	// 在创建完所有资产后，更新数据表
	if (ID)
	{
		if (!WeaponDataIdTextBox || WeaponDataIdTextBox->GetText().IsEmpty())
		{
			FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("EmptyWeaponDataIdError", "请输入武器ID!"));
			return FReply::Handled();
		}

		UDataTable* ItemDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Gameplay/DataTable/DT_ItemList")));
		if (ItemDataTable)
		{
			WeaponDataId = FCString::Atoi(*WeaponDataIdTextBox->GetText().ToString());
			FString RowName = FString::FromInt(WeaponDataId);

			FItemData NewItemData;
			NewItemData.ItemID = WeaponDataId;
			NewItemData.Display = FText::FromString(WeaponId);
			NewItemData.InventoryItemDefinition = ID->GetClass();
			ItemDataTable->AddRow(*RowName, NewItemData);
			ItemDataTable->Modify();

			if (UPackage* Package = ItemDataTable->GetPackage())
			{
				Package->MarkPackageDirty();
				FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
				FSavePackageArgs SaveArgs;
				SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
				UPackage::SavePackage(Package, ItemDataTable, *PackageFileName, SaveArgs);
			}
		}
		else
		{
			FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("DataTableLoadError", "无法加载物品数据表!"));
			return FReply::Handled();
		}
	}

	if (PickupBP)
	{
		ANeonItemInteract* PickupCDO = Cast<ANeonItemInteract>(PickupBP->GeneratedClass->GetDefaultObject());

		if (PickupCDO)
		{
			PickupCDO->Modify();
			PickupCDO->SetID(WeaponDataId);
			UPackage* Package = PickupCDO->GetPackage();
			if (Package)
			{
				Package->MarkPackageDirty();
				FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
				FSavePackageArgs SaveArgs;
				SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
				UPackage::SavePackage(Package, PickupBP, *PackageFileName, SaveArgs);
			}
		}
	}
	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("AssetGenerationSuccess", "武器配置文件生成成功!"));
	return FReply::Handled();
}

bool SWeaponAssetGeneratorTool::CreateFolderStructure(const FString& BasePath, const FString& WeaponType, const FString& WeaponId)
{
	IFileManager& FileManager = IFileManager::Get();
	FString FullPath = FPaths::ProjectContentDir() + BasePath.RightChop(5); // 移除'/Game/'前缀

	return FileManager.MakeDirectory(*FullPath, true);
}

template <typename T>
T* SWeaponAssetGeneratorTool::CreateAsset(const FString& AssetPath, const FString& AssetName)
{
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();

	FString PackageName = AssetPath + TEXT("/") + AssetName;

	// 检查资产是否已存在
	if (UObject* ExistingAsset = StaticLoadObject(T::StaticClass(), nullptr, *PackageName))
	{
		return Cast<T>(ExistingAsset);
	}

	// 判断是否是数据资产
	if (T::StaticClass()->IsChildOf(UDataAsset::StaticClass()))
	{
		// 创建数据资产
		UPackage* Package = CreatePackage(*PackageName);
		T* NewAsset = NewObject<T>(Package, T::StaticClass(), *AssetName, RF_Public | RF_Standalone);

		if (NewAsset)
		{
			// 标记包为脏
			Package->MarkPackageDirty();

			// 保存包
			FString PackageFileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
			FSavePackageArgs SaveArgs;
			SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			UPackage::SavePackage(Package, NewAsset, *PackageFileName, SaveArgs);

			return NewAsset;
		}
	}
	else
	{
		// 为蓝图类型创建资产
		UBlueprintFactory* Factory = NewObject<UBlueprintFactory>();
		Factory->ParentClass = T::StaticClass();

		// 创建包
		UPackage* Package = CreatePackage(*PackageName);
		Package->FullyLoad();

		// 创建蓝图资产
		UBlueprint* NewBP = Cast<UBlueprint>(AssetTools.CreateAsset(AssetName, AssetPath, UBlueprint::StaticClass(), Factory));
		if (NewBP)
		{
			// 编译蓝图
			FKismetEditorUtilities::CompileBlueprint(NewBP);

			// 标记包为脏
			Package->MarkPackageDirty();

			// 保存包
			FString PackageFileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
			FSavePackageArgs SaveArgs;
			SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			UPackage::SavePackage(Package, NewBP, *PackageFileName, SaveArgs);

			return Cast<T>(NewBP->GeneratedClass->GetDefaultObject());
		}
	}

	return nullptr;
}

TSharedRef<SWidget> SWeaponAssetGeneratorTool::MakeWeaponTypeWidget(TSharedPtr<FString> InOption)
{
	return SNew(STextBlock)
		.Text(FText::FromString(*InOption));
}

void SWeaponAssetGeneratorTool::OnWeaponTypeSelected(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo)
{
	if (NewSelection.IsValid())
	{
		SelectedWeaponType = NewSelection;
	}
}

FText SWeaponAssetGeneratorTool::GetSelectedWeaponTypeText() const
{
	return SelectedWeaponType.IsValid() ? FText::FromString(*SelectedWeaponType) : FText::GetEmpty();
}

UBlueprint* SWeaponAssetGeneratorTool::CreateBlueprintAsset(const FString& AssetPath, const FString& AssetName, const FString& ParentBlueprintPath)
{
	// 加载父蓝图
	UBlueprint* ParentBP = Cast<UBlueprint>(StaticLoadObject(UBlueprint::StaticClass(), nullptr, *ParentBlueprintPath));
	if (!ParentBP)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load parent blueprint: %s"), *ParentBlueprintPath);
		return nullptr;
	}

	// 创建包路径
	FString PackageName = AssetPath + TEXT("/") + AssetName;
	UPackage* Package = CreatePackage(*PackageName);

	// 确保包是唯一的
	Package->FullyLoad();

	// 检查是否已存在资产
	UObject* ExistingObject = FindObject<UObject>(Package, *AssetName);
	if (ExistingObject)
	{
		UE_LOG(LogTemp, Warning, TEXT("Asset already exists: %s"), *PackageName);
		return Cast<UBlueprint>(ExistingObject);
	}

	// 创建蓝图
	UBlueprint* NewBP = FKismetEditorUtilities::CreateBlueprint(
		ParentBP->GeneratedClass,
		Package,
		FName(*AssetName),
		BPTYPE_Normal,
		UBlueprint::StaticClass(),
		UBlueprintGeneratedClass::StaticClass()
	);

	if (NewBP)
	{
		// 标记包为脏
		Package->MarkPackageDirty();

		// 保存包
		FString PackageFileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		UPackage::SavePackage(Package, NewBP, *PackageFileName, SaveArgs);
	}

	return NewBP;
}

void SSkeletalMeshPickerWindow::Construct(const FArguments& InArgs)
{
	SelectedMesh = nullptr;

	SWindow::Construct(SWindow::FArguments()
	                   .Title(LOCTEXT("PickSkeletalMesh", "选择骨骼网格体"))
	                   .ClientSize(FVector2D(450, 450))
	                   .SupportsMaximize(false)
	                   .SupportsMinimize(false)
	);

	SetContent(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SObjectPropertyEntryBox)
			.ObjectPath(this, &SSkeletalMeshPickerWindow::GetSelectedMeshPath)
			.AllowedClass(USkeletalMesh::StaticClass())
			.OnObjectChanged(this, &SSkeletalMeshPickerWindow::OnAssetSelected)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5, 0)
			[
				SNew(SButton)
				.Text(LOCTEXT("Confirm", "确认"))
				.OnClicked(this, &SSkeletalMeshPickerWindow::OnConfirmClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.Text(LOCTEXT("Cancel", "取消"))
				.OnClicked(this, &SSkeletalMeshPickerWindow::OnCancelClicked)
			]
		]
	);
}

void SSkeletalMeshPickerWindow::OnAssetSelected(const FAssetData& AssetData)
{
	SelectedMesh = Cast<USkeletalMesh>(AssetData.GetAsset());
}

FReply SSkeletalMeshPickerWindow::OnConfirmClicked()
{
	RequestDestroyWindow();
	return FReply::Handled();
}

FReply SSkeletalMeshPickerWindow::OnCancelClicked()
{
	SelectedMesh = nullptr;
	RequestDestroyWindow();
	return FReply::Handled();
}

FString SSkeletalMeshPickerWindow::GetSelectedMeshPath() const
{
	return SelectedMesh ? SelectedMesh->GetPathName() : FString();
}

#undef LOCTEXT_NAMESPACE
