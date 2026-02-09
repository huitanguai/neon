// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonEditor.h"

#include "AbilitySystemGlobals.h"
#include "DataValidationModule.h"
#include "Development/LyraDeveloperSettings.h"
#include "Editor/UnrealEdEngine.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GameEditorStyle.h"
#include "GameModes/LyraExperienceManager.h"
#include "GameplayAbilitiesEditorModule.h"
#include "GameplayCueInterface.h"
#include "GameplayCueNotify_Burst.h"
#include "GameplayCueNotify_BurstLatent.h"
#include "GameplayCueNotify_Looping.h"
#include "HairStrandsInterface.h"
#include "Private/AssetTypeActions_LyraContextEffectsLibrary.h"
#include "ToolMenu.h"
#include "ToolMenus.h"
#include "UObject/UObjectIterator.h"
#include "UnrealEdGlobals.h"
#include "Validation/EditorValidator.h"
#include "Widgets/Docking/SDockTab.h"
#include "LevelEditor.h"
#include "Task/StateTreeNodeCustomization/StateTreeAnyEnumCustomization.h"
#include "Tools/AbilityTagRelationshipMappingTool/AbilityTagRelationshipMappingTool.h"
#include "Tools/AnimationEditingTool/WeaponOffsetOverlayTool/WeaponOffsetOverlayTool.h"
#include "Tools/AnimationReminderTool/AnimationReminderTool.h"
#include "Tools/AnimationExportTool/AnimationExportYupTool.h"
#include "Templates/UniquePtr.h"
#include "Tools/MontageInterruptTool/UI/SlotInterruptEditorTabHost.h"
#include "Tools/VFXPerformanceTool/VFXPerformanceTool.h"
#include "Tools/WeaponAssetGeneratorTool/WeaponAssetGeneratorTool.h"
#include "Tools/AssetValidationReportGenerator/AssetValidationReportGeneratorTool.h"
#include "Tools/MontageSlotAutoCreator/MontageSlotAutoCreatorManager.h"
#include "Utilities/ExtractLandscapeToFBX.h"
#include "ISettingsModule.h"
#include "Validation/AssetPrefixConventionSettings.h"
#include "Validation/EditorValidatorGeneralSettings.h"
#include "Validation/SkeletalMeshValidationSettings.h"
#include "Validation/StaticMeshValidationSettings.h"
#include "Validation/TextureValidationSettings.h"
#include "Modules/ModuleManager.h"
#include "Task/NeonTaskLevelInstance.h"
#include "Utilities/NeonTaskLevelInstanceCustomization.h"
#include "Tools/MontageBlendTool/MontageBlendEditorTool.h"

extern void RegisterAkEventPathRestriction();

class SWidget;

#define LOCTEXT_NAMESPACE "NeonEditor"

DEFINE_LOG_CATEGORY(LogNeonEditor);

// This function tells the GameplayCue editor what classes to expose when creating new notifies.
static void GetGameplayCueDefaultClasses(TArray<UClass*>& Classes)
{
	Classes.Empty();
	Classes.Add(UGameplayCueNotify_Burst::StaticClass());
	Classes.Add(AGameplayCueNotify_BurstLatent::StaticClass());
	Classes.Add(AGameplayCueNotify_Looping::StaticClass());
}

// This function tells the GameplayCue editor what classes to search for GameplayCue events.
static void GetGameplayCueInterfaceClasses(TArray<UClass*>& Classes)
{
	Classes.Empty();

	for (UClass* Class : TObjectRange<UClass>())
	{
		if (Class->IsChildOf<AActor>() && Class->ImplementsInterface(UGameplayCueInterface::StaticClass()))
		{
			Classes.Add(Class);
		}
	}
}

// This function tells the GameplayCue editor where to create the GameplayCue notifies based on their tag.
static FString GetGameplayCuePath(FString GameplayCueTag)
{
	FString Path = FString(TEXT("/Game"));

	//@TODO: Try plugins (e.g., GameplayCue.ShooterGame.Foo should be in ShooterCore or something)

	// Default path to the first entry in the UAbilitySystemGlobals::GameplayCueNotifyPaths.
	if (IGameplayAbilitiesModule::IsAvailable())
	{
		IGameplayAbilitiesModule& GameplayAbilitiesModule = IGameplayAbilitiesModule::Get();

		if (GameplayAbilitiesModule.IsAbilitySystemGlobalsAvailable())
		{
			UAbilitySystemGlobals* AbilitySystemGlobals = GameplayAbilitiesModule.GetAbilitySystemGlobals();
			check(AbilitySystemGlobals);

			TArray<FString> GetGameplayCueNotifyPaths = AbilitySystemGlobals->GetGameplayCueNotifyPaths();

			if (GetGameplayCueNotifyPaths.Num() > 0)
			{
				Path = GetGameplayCueNotifyPaths[0];
			}
		}
	}

	GameplayCueTag.RemoveFromStart(TEXT("GameplayCue."));

	FString NewDefaultPathName = FString::Printf(TEXT("%s/GCN_%s"), *Path, *GameplayCueTag);

	return NewDefaultPathName;
}

static bool HasPlayWorld()
{
	return GEditor->PlayWorld != nullptr;
}

static bool HasNoPlayWorld()
{
	return !HasPlayWorld();
}

static bool HasPlayWorldAndRunning()
{
	return HasPlayWorld() && !GUnrealEd->PlayWorld->bDebugPauseExecution;
}

static void OpenCommonMap_Clicked(const FString MapPath)
{
	if (ensure(MapPath.Len()))
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(MapPath);
	}
}

static bool CanShowCommonMaps()
{
	return HasNoPlayWorld() && !GetDefault<ULyraDeveloperSettings>()->CommonEditorMaps.IsEmpty();
}

static TSharedRef<SWidget> GetCommonMapsDropdown()
{
	FMenuBuilder MenuBuilder(true, nullptr);
	
	for (const FSoftObjectPath& Path : GetDefault<ULyraDeveloperSettings>()->CommonEditorMaps)
	{
		if (!Path.IsValid())
		{
			continue;
		}
		
		const FText DisplayName = FText::FromString(Path.GetAssetName());
		MenuBuilder.AddMenuEntry(
			DisplayName,
			LOCTEXT("CommonPathDescription", "Opens this map in the editor"),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&OpenCommonMap_Clicked, Path.ToString()),
				FCanExecuteAction::CreateStatic(&HasNoPlayWorld),
				FIsActionChecked(),
				FIsActionButtonVisible::CreateStatic(&HasNoPlayWorld)
			)
		);
	}

	return MenuBuilder.MakeWidget();
}

static void CheckGameContent_Clicked()
{
	UEditorValidator::ValidateCheckedOutContent(/*bInteractive=*/true, EDataValidationUsecase::Manual);
}

static void RegisterGameEditorMenus()
{
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& Section = Menu->AddSection("PlayGameExtensions", TAttribute<FText>(), FToolMenuInsert("Play", EToolMenuInsertType::After));

	// Uncomment this to add a custom toolbar that is displayed during PIE
	// Useful for making easy access to changing game state artificially, adding cheats, etc
	// FToolMenuEntry BlueprintEntry = FToolMenuEntry::InitComboButton(
	// 	"OpenGameMenu",
	// 	FUIAction(
	// 		FExecuteAction(),
	// 		FCanExecuteAction::CreateStatic(&HasPlayWorld),
	// 		FIsActionChecked(),
	// 		FIsActionButtonVisible::CreateStatic(&HasPlayWorld)),
	// 	FOnGetContent::CreateStatic(&YourCustomMenu),
	// 	LOCTEXT("GameOptions_Label", "Game Options"),
	// 	LOCTEXT("GameOptions_ToolTip", "Game Options"),
	// 	FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.OpenLevelBlueprint")
	// );
	// BlueprintEntry.StyleNameOverride = "CalloutToolbar";
	// Section.AddEntry(BlueprintEntry);

	FToolMenuEntry CheckContentEntry = FToolMenuEntry::InitToolBarButton(
		"CheckContent",
		FUIAction(
			FExecuteAction::CreateStatic(&CheckGameContent_Clicked),
			FCanExecuteAction::CreateStatic(&HasNoPlayWorld),
			FIsActionChecked(),
			FIsActionButtonVisible::CreateStatic(&HasNoPlayWorld)),
		LOCTEXT("CheckContentButton", "Check Content"),
		LOCTEXT("CheckContentDescription", "Runs the Content Validation job on all checked out assets to look for warnings and errors"),
		FSlateIcon(FGameEditorStyle::GetStyleSetName(), "GameEditor.CheckContent")
	);
	CheckContentEntry.StyleNameOverride = "CalloutToolbar";
	Section.AddEntry(CheckContentEntry);

	FToolMenuEntry CommonMapEntry = FToolMenuEntry::InitComboButton(
		"CommonMapOptions",
		FUIAction(
			FExecuteAction(),
			FCanExecuteAction::CreateStatic(&HasNoPlayWorld),
			FIsActionChecked(),
			FIsActionButtonVisible::CreateStatic(&CanShowCommonMaps)),
		FOnGetContent::CreateStatic(&GetCommonMapsDropdown),
		LOCTEXT("CommonMaps_Label", "Common Maps"),
		LOCTEXT("CommonMaps_ToolTip", "Some commonly desired maps while using the editor"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Level")
	);
	CommonMapEntry.StyleNameOverride = "CalloutToolbar";
	Section.AddEntry(CommonMapEntry);
}

static const FName SlotInterruptEditorTabName = FName("SlotInterruptEditorTab");

#pragma region EngineToolRegister

void RegisterEngineToolSubMenu()
{
	// 扩展Window菜单，添加Engine Tools分组和子菜单
	UToolMenu *Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSection");
	Section.AddSubMenu(
	"EngineToolsMenu",
	LOCTEXT("EngineToolsMenuLabel", "Engine Tools"),
	LOCTEXT("EngineToolsMenuTooltip", "Engine related tools"),
	FNewToolMenuChoice()
	);
}

TSharedRef<SDockTab> SpawnSlotInterruptEditorTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SSlotInterruptEditorTabHost)
		];
}

void RegisterSlotInterruptEditorTab()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(SlotInterruptEditorTabName, FOnSpawnTab::CreateStatic(&SpawnSlotInterruptEditorTab))
			.SetDisplayName(NSLOCTEXT("SlotInterruptEditor", "TabTitle", "蒙太奇打断功能编辑器"))
			.SetMenuType(ETabSpawnerMenuType::Hidden);
	
	UToolMenu* SubMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");
	FToolMenuSection& SubMenuSection = SubMenu->AddSection("EngineToolsSubSection");
	SubMenuSection.AddMenuEntry(
				"SlotInterruptEditorTabEntry",
				LOCTEXT("SlotInterruptEditorTabLabel", "蒙太奇打断功能编辑器"),
				LOCTEXT("SlotInterruptEditorTabTooltip", "打开蒙太奇打断功能编辑器"),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(SlotInterruptEditorTabName); }))
			);	
}

// MontageBlendEditorTool  蒙太奇混合编辑器
static const FName MontageBlendEditorToolTabName = FName("MontageBlendEditorToolTab");

TSharedRef<SDockTab> SpawnMontageBlendEditorToolTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
	   .TabRole(ETabRole::NomadTab)
	   [
		  SNew(SMontageBlendEditorTool)  // 使用对应的蒙太奇编辑器控件
		   // SNew(SWeaponOffsetOverlayTool)
	   ];
	
}

void RegisterMontageBlendEditorToolTab()
{
	// 注册蒙太奇混合编辑器工具标签页
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(MontageBlendEditorToolTabName, FOnSpawnTab::CreateStatic(&SpawnMontageBlendEditorToolTab))
	   .SetDisplayName(NSLOCTEXT("MontageBlendEditorTool", "TabTitle", "3C手感编辑器"))
	   .SetMenuType(ETabSpawnerMenuType::Hidden);

	// 扩展主菜单，添加一个新的菜单项来打开蒙太奇混合编辑器
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");    
    
	FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSubSection");        
    
	Section.AddMenuEntry(
	   "MontageBlendEditorToolTabEntry",
	   LOCTEXT("MontageBlendEditorToolTabLabel", "3C手感编辑器"),
	   LOCTEXT("MontageBlendEditorToolTabTooltip", "打开3C手感编辑器"),
	   FSlateIcon(),
	   FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(MontageBlendEditorToolTabName); }))
	);
}
//WeaponOffsetOverlayTool  枪械配置编辑器
static const FName WeaponOffsetOverlayToolTabName = FName("WeaponOffsetOverlayToolTab");

TSharedRef<SDockTab> SpawnWeaponOffsetOverlayToolTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
	   .TabRole(ETabRole::NomadTab)
	   [
		  SNew(SWeaponOffsetOverlayTool)
	   ];
}

void RegisterWeaponOffsetOverlayToolTab()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(WeaponOffsetOverlayToolTabName, FOnSpawnTab::CreateStatic(&SpawnWeaponOffsetOverlayToolTab))
	   .SetDisplayName(NSLOCTEXT("WeaponOffsetOverlayTool", "TabTitle", "枪械配置编辑器"))
	   .SetMenuType(ETabSpawnerMenuType::Hidden);

	// 直接扩展菜单，不用FToolMenuOwnerScoped
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");	
	
	FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSubSection");		
	
	Section.AddMenuEntry(
	   "WeaponOffsetOverlayToolTabEntry",
	   LOCTEXT("WeaponOffsetOverlayToolTabLabel", "枪械配置编辑器"),
	   LOCTEXT("WeaponOffsetOverlayToolTabTooltip", "打开枪械配置编辑器"),
	   FSlateIcon(),
	   FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(WeaponOffsetOverlayToolTabName); }))
	);
}

//VFXPerformanceTool  特效性能工具
static const FName VFXPerformanceToolTabName = FName("VFXPerformanceToolTab");

TSharedRef<SDockTab> SpawnVFXPerformanceToolTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
	   .TabRole(ETabRole::NomadTab)
	   [
		  SNew(SVFXPerformanceTool)
	   ];
}

void RegisterVFXPerformanceToolTab()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(VFXPerformanceToolTabName, FOnSpawnTab::CreateStatic(&SpawnVFXPerformanceToolTab))
	   .SetDisplayName(NSLOCTEXT("VFXPerformanceTool", "TabTitle", "特效检测工具"))
	   .SetMenuType(ETabSpawnerMenuType::Hidden);

	// 直接扩展菜单，不用FToolMenuOwnerScoped
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");	
	
	FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSubSection");		
	
	Section.AddMenuEntry(
	   "VFXPerformanceToolTabEntry",
	   LOCTEXT("VFXPerformanceToolTabLabel", "特效检测工具"),
	   LOCTEXT("VFXPerformanceToolTabTooltip", "打开特效检测工具"),
	   FSlateIcon(),
	   FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(VFXPerformanceToolTabName); }))
	);
}

//状态互斥表编辑器
static const FName AbilityTagRelationshipMappingToolTabName = FName("AbilityTagRelationshipMappingTool");

TSharedRef<SDockTab> SpawnAbilityTagRelationshipMappingToolTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
	   .TabRole(ETabRole::NomadTab)
	   [
		  SNew(SAbilityTagRelationshipMappingTool)
	   ];
}

void RegisterAbilityTagRelationshipMappingToolTab()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(AbilityTagRelationshipMappingToolTabName, FOnSpawnTab::CreateStatic(&SpawnAbilityTagRelationshipMappingToolTab))
	   .SetDisplayName(NSLOCTEXT("AbilityTagRelationshipMappingTool", "TabTitle", "互斥表编辑器"))
	   .SetMenuType(ETabSpawnerMenuType::Hidden);

	// 直接扩展菜单，不用FToolMenuOwnerScoped
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");	
	
	FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSubSection");		
	
	Section.AddMenuEntry(
	   "AbilityTagRelationshipMappingToolTabEntry",
	   LOCTEXT("AbilityTagRelationshipMappingToolTabLabel", "互斥表编辑器"),
	   LOCTEXT("AbilityTagRelationshipMappingToolTabTooltip", "打开互斥表编辑器"),
	   FSlateIcon(),
	   FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(AbilityTagRelationshipMappingToolTabName); }))
	);
}


// 添加新的工具注册 - 在现有RegisterWeaponOffsetOverlayToolTab函数之后
static const FName WeaponAssetGeneratorToolTabName = FName("WeaponAssetGeneratorToolTab");

TSharedRef<SDockTab> SpawnWeaponAssetGeneratorToolTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab)
        .TabRole(ETabRole::NomadTab)
        [
            SNew(SWeaponAssetGeneratorTool)
        ];
}

void RegisterWeaponAssetGeneratorToolTab()
{
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(WeaponAssetGeneratorToolTabName, FOnSpawnTab::CreateStatic(&SpawnWeaponAssetGeneratorToolTab))
        .SetDisplayName(NSLOCTEXT("WeaponAssetGeneratorTool", "TabTitle", "武器资产生成器"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);

    // 添加到现有菜单
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window.EngineToolsMenu");
    FToolMenuSection& Section = Menu->FindOrAddSection("EngineToolsSubSection");
    Section.AddMenuEntry(
        "WeaponAssetGeneratorToolTabEntry",
        LOCTEXT("WeaponAssetGeneratorToolTabLabel", "武器资产生成器"),
        LOCTEXT("WeaponAssetGeneratorToolTabTooltip", "打开武器资产生成器工具"),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(WeaponAssetGeneratorToolTabName); }))
    );
}

//Asset Validation Report Generator Tool
void RegisterAssetValidationReportGeneratorToolTab()
{
    FAssetValidationReportGeneratorTool::RegisterMenus();
}
#pragma endregion

/**
 * FLyraEditorModule
 */
class FNeonEditorModule : public FDefaultGameModuleImpl
{
	typedef FNeonEditorModule ThisClass;
	
	virtual void StartupModule() override
	{
		FGameEditorStyle::Initialize();

		if (!IsRunningGame())
		{
			FModuleManager::Get().OnModulesChanged().AddRaw(this, &FNeonEditorModule::ModulesChangedCallback);

			BindGameplayAbilitiesEditorDelegates();

			if (FSlateApplication::IsInitialized())
			{
				ToolMenusHandle = UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&RegisterGameEditorMenus));
				RegisterEngineToolSubMenu();
				RegisterSlotInterruptEditorTab();
				RegisterWeaponOffsetOverlayToolTab();
				RegisterWeaponAssetGeneratorToolTab();
				RegisterVFXPerformanceToolTab();
				RegisterAbilityTagRelationshipMappingToolTab();
				RegisterAssetValidationReportGeneratorToolTab();
				RegisterMontageBlendEditorToolTab();
				UExtractLandscapeToFBX::RegisterContentBrowserContextMenu();
			}

			FEditorDelegates::BeginPIE.AddRaw(this, &ThisClass::OnBeginPIE);
			FEditorDelegates::EndPIE.AddRaw(this, &ThisClass::OnEndPIE);
			
			MontageSlotAutoCreatorManager = MakeUnique<FMontageSlotAutoCreatorManager>();
			AnimationReminderTool = MakeUnique<FAnimationReminderTool>();
			AnimationExportYupTool = MakeUnique<FAnimationExportYupTool>();

			MontageSlotAutoCreatorManager->Initialize();
			AnimationReminderTool->Initialize();
			AnimationExportYupTool->Initialize();
		}

		// Register the Context Effects Library asset type actions.
		{
			IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			TSharedRef<FAssetTypeActions_LyraContextEffectsLibrary> AssetAction = MakeShared<FAssetTypeActions_LyraContextEffectsLibrary>();
			LyraContextEffectsLibraryAssetAction = AssetAction;
			AssetTools.RegisterAssetTypeActions(AssetAction);
		}

		// 注册局内StateTree任务系统细节面板
		{
			FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
			PropertyModule.RegisterCustomPropertyTypeLayout(
				"TaskStateTreeCondition_Enum",
				FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FTaskStateTreeConditionEnumCustomization::MakeInstance)
			);
			PropertyModule.NotifyCustomizationModuleChanged();
		}

		// 注册关卡内TaskLevelInstance细节面板
		{
			FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
			PropertyModule.RegisterCustomClassLayout(ANeonTaskLevelInstance::StaticClass()->GetFName(), FOnGetDetailCustomizationInstance::CreateStatic(&FNeonTaskLevelInstanceCustomization::MakeInstance));
		}

		// 注册独立ini Settings配置
		{
			TMap<FString, const TWeakObjectPtr<UObject>> SettingDefaultObjectMap = {
				{"AssetPrefix Convention Settings", GetMutableDefault<UAssetPrefixConventionSettings>()},
				{"SkeletalMesh Validation Settings", GetMutableDefault<USkeletalMeshValidationSettings>()},
				{"StaticMesh Validation Settings", GetMutableDefault<UStaticMeshValidationSettings>()},
				{"Texture Validation Settings", GetMutableDefault<UTextureValidationSettings>()},
				{"Editor Validator General Settings", GetMutableDefault<UEditorValidatorGeneralSettings>()},
			};

			auto& SettingsModule = FModuleManager::LoadModuleChecked<ISettingsModule>("Settings");
			for (const auto& KV : SettingDefaultObjectMap)
			{
				UE_LOG(LogNeonEditor, Log, TEXT("Project Settings Neon Tab <- [%s]"), *KV.Key);
				SettingsModule.RegisterSettings("Project", "Neon", *KV.Key,
					FText::AsLocalizable_Advanced(TEXT("Neon"), TEXT("Settings"), *KV.Key),
					FText::AsLocalizable_Advanced(TEXT("Neon"), TEXT("Settings"), *KV.Key),
					KV.Value
				);
			}
		}

		// 注册Wwise事件路径限制自定义属性面板
		RegisterAkEventPathRestriction();
	}

	void OnBeginPIE(bool bIsSimulating)
	{
		ULyraExperienceManager* ExperienceManager = GEngine->GetEngineSubsystem<ULyraExperienceManager>();
		check(ExperienceManager);
		ExperienceManager->OnPlayInEditorBegun();
	}

	void OnEndPIE(bool bIsSimulating)
	{
	}

	virtual void ShutdownModule() override
	{
		if (MontageSlotAutoCreatorManager.IsValid())
		{
			MontageSlotAutoCreatorManager->Shutdown();
			MontageSlotAutoCreatorManager.Reset();
		}
		if (AnimationReminderTool.IsValid())
		{
			AnimationReminderTool->Shutdown();
			AnimationReminderTool.Reset();
		}
		if (AnimationExportYupTool.IsValid())
		{
			AnimationExportYupTool->Shutdown();
			AnimationExportYupTool.Reset();
		}
		// Unregister the Context Effects Library asset type actions.
		{
			FAssetToolsModule* AssetToolsModule = FModuleManager::GetModulePtr<FAssetToolsModule>("AssetTools");
			TSharedPtr<IAssetTypeActions> AssetAction = LyraContextEffectsLibraryAssetAction.Pin();
			if (AssetToolsModule && AssetAction)
			{
				AssetToolsModule->Get().UnregisterAssetTypeActions(AssetAction.ToSharedRef());
			}
		}

		FEditorDelegates::BeginPIE.RemoveAll(this);
		FEditorDelegates::EndPIE.RemoveAll(this);

		// Undo UToolMenus
		if (UObjectInitialized() && ToolMenusHandle.IsValid())
		{
			UToolMenus::UnRegisterStartupCallback(ToolMenusHandle);
		}
		UExtractLandscapeToFBX::UnregisterContentBrowserContextMenu();

		UnbindGameplayAbilitiesEditorDelegates();
		FModuleManager::Get().OnModulesChanged().RemoveAll(this);
		FGameEditorStyle::Shutdown();

		if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
		{
			FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
			PropertyModule.UnregisterCustomPropertyTypeLayout("AkEventPathRestrction");
		}
	}

protected:

	static void BindGameplayAbilitiesEditorDelegates()
	{
		IGameplayAbilitiesEditorModule& GameplayAbilitiesEditorModule = IGameplayAbilitiesEditorModule::Get();

		GameplayAbilitiesEditorModule.GetGameplayCueNotifyClassesDelegate().BindStatic(&GetGameplayCueDefaultClasses);
		GameplayAbilitiesEditorModule.GetGameplayCueInterfaceClassesDelegate().BindStatic(&GetGameplayCueInterfaceClasses);
		GameplayAbilitiesEditorModule.GetGameplayCueNotifyPathDelegate().BindStatic(&GetGameplayCuePath);
	}

	static void UnbindGameplayAbilitiesEditorDelegates()
	{
		if (IGameplayAbilitiesEditorModule::IsAvailable())
		{
			IGameplayAbilitiesEditorModule& GameplayAbilitiesEditorModule = IGameplayAbilitiesEditorModule::Get();
			GameplayAbilitiesEditorModule.GetGameplayCueNotifyClassesDelegate().Unbind();
			GameplayAbilitiesEditorModule.GetGameplayCueInterfaceClassesDelegate().Unbind();
			GameplayAbilitiesEditorModule.GetGameplayCueNotifyPathDelegate().Unbind();
		}
	}

	void ModulesChangedCallback(FName ModuleThatChanged, EModuleChangeReason ReasonForChange)
	{
		if ((ReasonForChange == EModuleChangeReason::ModuleLoaded) && (ModuleThatChanged.ToString() == TEXT("GameplayAbilitiesEditor")))
		{
			BindGameplayAbilitiesEditorDelegates();
		}
	}

private:
	TWeakPtr<IAssetTypeActions> LyraContextEffectsLibraryAssetAction;
	FDelegateHandle ToolMenusHandle;
	
	/** 蒙太奇自动插槽创建管理器 */
	TUniquePtr<FMontageSlotAutoCreatorManager> MontageSlotAutoCreatorManager;
	/** 监听动画序列长度改变*/
	TUniquePtr<FAnimationReminderTool> AnimationReminderTool;
	/** 监听动画导出并执行Yup校正*/
	TUniquePtr<FAnimationExportYupTool> AnimationExportYupTool;
};

IMPLEMENT_MODULE(FNeonEditorModule, NeonEditor);

#undef LOCTEXT_NAMESPACE
