// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

#include "ExtractLandscapeToFBX.h"

#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"

#include "Exporters/Exporter.h"
#include "Landscape.h"
#include "LandscapeProxy.h"
#include "Editor/UnrealEd/Private/FbxExporter.h"
#include "Developer/DesktopPlatform/Public/DesktopPlatformModule.h"
#include "CoreGlobals.h"
#include "Runtime/Core/Public/Misc/FeedbackContext.h"
#include "Editor/UnrealEd/Public/FileHelpers.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "AssetRegistry/AssetRegistryModule.h"

DECLARE_LOG_CATEGORY_EXTERN(LandscapeToFBX, Log, All)
DEFINE_LOG_CATEGORY(LandscapeToFBX)

#define LOCTEXT_NAMESPACE "ExtractLandscapeToFBX"


//DECLARE_LOG_CATEGORY_EXTERN(LandscapeToFBX, Log, All);

// 注册内容浏览器上下文菜单
void UExtractLandscapeToFBX::RegisterContentBrowserContextMenu()
{
    FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));

    TArray<FContentBrowserMenuExtender_SelectedAssets>& CBMenuExtenderDelegates = ContentBrowserModule.GetAllAssetViewContextMenuExtenders();

    CBMenuExtenderDelegates.Add(FContentBrowserMenuExtender_SelectedAssets::CreateStatic(&UExtractLandscapeToFBX::OnExtendContentBrowserAssetSelectionMenu));
}

// 注销内容浏览器上下文菜单
void UExtractLandscapeToFBX::UnregisterContentBrowserContextMenu()
{
    if (FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
    {
        FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));

        TArray<FContentBrowserMenuExtender_SelectedAssets>& CBMenuExtenderDelegates = ContentBrowserModule.GetAllAssetViewContextMenuExtenders();

        CBMenuExtenderDelegates.RemoveAll([](const FContentBrowserMenuExtender_SelectedAssets& Delegate) {
            return false;
        });
    }
}

// 创建资产选择菜单扩展器
TSharedRef<FExtender> UExtractLandscapeToFBX::OnExtendContentBrowserAssetSelectionMenu(const TArray<FAssetData>& SelectedAssets)
{
    TSharedRef<FExtender> MenuExtender = MakeShareable(new FExtender());

    if (SelectedAssets.Num() > 0)
    {
        MenuExtender->AddMenuExtension(
            "CommonAssetActions",
            //"ExtractLandscapeToFBX",
            EExtensionHook::After,
            nullptr,
            FMenuExtensionDelegate::CreateStatic(&UExtractLandscapeToFBX::AddAssetContextMenuEntries, SelectedAssets)
        );
    }

    return MenuExtender;
}



// 添加上下文菜单项
void UExtractLandscapeToFBX::AddAssetContextMenuEntries(FMenuBuilder& MenuBuilder, TArray<FAssetData> SelectedAssets)
{
    // 检查选中的资产中是否包含 Level 类型
    bool bHasLevel = false;
    for (const FAssetData& AssetData : SelectedAssets)
    {
        if (AssetData.AssetClassPath.ToString().Contains(::StaticClass<UWorld>()->GetClassPathName().ToString()))
        {
            bHasLevel = true;
            break;
        }
    }

    // 只有当选中的资产包含 Level 时才显示菜单
    if (!bHasLevel)
    {
        return;
    }

    MenuBuilder.BeginSection("LevelManager", LOCTEXT("LevelManager", "关卡管理"));
    {
        // 创建"导出地形"
        MenuBuilder.AddMenuEntry(
            LOCTEXT("LandscapeToFBX", "地形导出到FBX"),
            LOCTEXT("LandscapeToFBXTooltip", "把关卡内的所有地形导出到一个FBX"),
            FSlateIcon(FAppStyle::GetAppStyleSetName(), "AssetActions.CreateSprite"),
                FExecuteAction::CreateLambda([SelectedAssets]() 
                {
                    ExportLandscapeToFBX(SelectedAssets);
                })
        );

        //// 创建"导出地形"子菜单，包含三个功能
        //MenuBuilder.AddSubMenu(
        //    LOCTEXT("LandscapeToFBX", "地形导出到FBX"),
        //    LOCTEXT("LandscapeToFBXTooltip", "把关卡内的所有地形导出到一个FBX"),
        //    FNewMenuDelegate::CreateLambda([SelectedAssets](FMenuBuilder& SubMenuBuilder) {
        //        // 添加评论
        //        SubMenuBuilder.AddMenuEntry(
        //            LOCTEXT("AddComment", "添加评论BBBBBB"),
        //            LOCTEXT("AddCommentTooltip", "为选中的资产添加评论"),
        //            FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Comment"),
        //            FUIAction(
        //                FExecuteAction::CreateLambda([ SelectedAssets]() {
        //                    if (SelectedAssets.Num() > 0)
        //                    {
        //                    }
        //                    }),
        //                FCanExecuteAction::CreateLambda([SelectedAssets]() {
        //                    return SelectedAssets.Num() == 1; // 只有选中一个资产时才启用
        //                    })
        //            )
        //        );

        //        // 添加检查清单项目
        //        SubMenuBuilder.AddMenuEntry(
        //            LOCTEXT("AddChecklistItem", "添加检查清单项目BBBBB"),
        //            LOCTEXT("AddChecklistItemTooltip", "为选中的资产添加检查清单项目"),
        //            FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Check"),
        //            FUIAction(
        //                FExecuteAction::CreateLambda([SelectedAssets]() {
        //                    if (SelectedAssets.Num() > 0)
        //                    {
        //                    }
        //                    }),
        //                FCanExecuteAction::CreateLambda([SelectedAssets]() {
        //                    return SelectedAssets.Num() == 1; // 只有选中一个资产时才启用
        //                    })
        //            )
        //        );

        //        // 添加标签
        //        SubMenuBuilder.AddMenuEntry(
        //            LOCTEXT("AddTag", "添加标签BBBBBB"),
        //            LOCTEXT("AddTagTooltip", "为选中的资产添加标签"),
        //            FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Tag"),
        //            FUIAction(
        //                FExecuteAction::CreateLambda([SelectedAssets]() {
        //                    if (SelectedAssets.Num() > 0)
        //                    {
        //                    }
        //                    }),
        //                FCanExecuteAction::CreateLambda([SelectedAssets]() {
        //                    return SelectedAssets.Num() == 1; // 只有选中一个资产时才启用
        //                    })
        //            )
        //        );

        //        // 分隔符
        //        SubMenuBuilder.AddMenuSeparator();

        //        
        //        }),
        //    false, // bInOpenSubMenuOnClick
        //    FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Tag") // 使用标签图标作为主菜单图标
        //);

    }
    MenuBuilder.EndSection();
}


class FLevelExporterFBXNodeNameAdapter : public INodeNameAdapter
{
public:
    virtual FString GetActorNodeName(const AActor* InActor) override
    {
        if (ActorNames.Contains(InActor))
        {
            return ActorNames[InActor].ToString();
        }

        FString ActorNodeName = InActor->GetActorLabel();

        if (UniqueActorNames.Contains(ActorNodeName))
        {
            FString ActorNodeNamePrefix = ActorNodeName;
            int32 ActorNodeNameIndex = 1;
            FActorLabelUtilities::SplitActorLabel(ActorNodeNamePrefix, ActorNodeNameIndex);

            do
            {
                ActorNodeName = FString::Printf(TEXT("%s%d"), *ActorNodeNamePrefix, ++ActorNodeNameIndex);
            } while (UniqueActorNames.Contains(ActorNodeName));
        }

        UniqueActorNames.Add(ActorNodeName);
        ActorNames.Add(InActor) = FName(ActorNodeName);

        return ActorNodeName;
    }

private:
    TSet<FString> UniqueActorNames;
    TMap<const AActor*, FName> ActorNames;
};


void UExtractLandscapeToFBX::ExportLandscapeToFBX(const TArray<FAssetData>& SelectedAssets)
{
    UnFbx::FFbxExporter* Exporter = UnFbx::FFbxExporter::GetInstance();

    FString LocalSaveFilePath;

    IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
    if (DesktopPlatform)
    {
		//Windows句柄, 窗口句柄
        const void* WindowHandle = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
        //选了多个文件的话就打开文件夹窗口
        if (SelectedAssets.Num() > 1)
        {
            if (DesktopPlatform->OpenDirectoryDialog(WindowHandle, TEXT("Choose a directory"), UExporter::CurrentFilename, UExporter::CurrentFilename))
            {
                UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Open Directory: %s"), *UExporter::CurrentFilename);
            }
            else
            {
                UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Open Directory is Cancel!"));
                return;
            }
        }
        else
        {
            const FAssetData& LocalAsetData = SelectedAssets[0];
            const FString& LocalDefaultFile = FPaths::GetBaseFilename(FEditorFileUtils::GetFilename(LocalAsetData.PackageName));
            TArray<FString> OutFilenames;
            if (DesktopPlatform->SaveFileDialog(WindowHandle, TEXT("Choose a file"), UExporter::CurrentFilename, LocalDefaultFile, TEXT("FBX File (*.FBX)|*.FBX"), EFileDialogFlags::None, OutFilenames))
            {
                if (OutFilenames.Num() > 0)
                {
                    LocalSaveFilePath = OutFilenames[0];
                }
                UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Open File: %s"), *LocalSaveFilePath);
            }
            else
            {
                UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Open File is Cancel!"));
                return;
            }
        }
    }
    else
    {
        UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Open Directory or File Dialog is Error!"));
        return;
    }

    bool ExportCancel = false;
    bool ExportAll = false;
    Exporter->FillExportOptions(false, true, UExporter::CurrentFilename, ExportCancel, ExportAll);
    if (ExportCancel)
    {
        UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Exporter is Cancel!"));
        return;
    }

    //显示进度条
    GWarn->BeginSlowTask(LOCTEXT("ExportingLevel", "导出关卡"), true);

    for (int32 CurrentIndex = 0; CurrentIndex< SelectedAssets.Num(); ++CurrentIndex)
    {
        GWarn->StatusForceUpdate(CurrentIndex, SelectedAssets.Num(), LOCTEXT("ExportingLevelToFBX", "正在导出关卡地形为FBX"));

        const FAssetData& LocalAsetData = SelectedAssets[CurrentIndex];

        UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX UActorDescContainerInstance AssetData=%s"), *LocalAsetData.GetFullName());
        UPackage* Package = LocalAsetData.GetPackage();
        if (!Package)
        {
            UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Select SelectedAssets is Empty"));
			continue;
        }
		UWorld* World = UWorld::FindWorldInPackage(Package);
		if (!World || !World->PersistentLevel)
		{
            UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Select SelectedAssets is Not a [umap]! Package=%s"), *Package->GetPathName());
            continue;
        }

		TArray<FGuid> ActorsToPin;
		UWorldPartition* LocalWorldPartition = World->GetWorldPartition();
		LocalWorldPartition->ForEachActorDescContainerInstanceBreakable([&](const UActorDescContainerInstance* ActorDescContainer)->bool
		{
			for (UActorDescContainerInstance::TConstIterator<> Iterator(ActorDescContainer); Iterator; ++Iterator)
			{
				const FWorldPartitionActorDesc* ActorDesc = Iterator->GetActorDesc();
				if (!ActorDesc)
				{
                    UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX UActorDescContainerInstance FWorldPartitionActorDesc is nullptr. ActorDescContainer=%s ActorDescClass=%s"),
                        *ActorDescContainer->GetFullName(), Iterator.GetActorClass() ? TEXT("nullptr") : *Iterator.GetActorClass()->GetName());
					continue;
				}
				ActorsToPin.Add(ActorDesc->GetGuid());

				//const auto& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
				//const FAssetData& ActorAssetData = AssetRegistry.GetAssetByObjectPath(ActorDesc->GetActorSoftPath());
				//ActorAssetData.GetAsset();
			}
			return true;
		});
		if (!ActorsToPin.IsEmpty())
		{
            UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Load WorldPartition Actors. ActorsToPinNum=%d"), ActorsToPin.Num());
			LocalWorldPartition->PinActors(ActorsToPin);
		}


        bool IsHasLandscape = false;
		// 遍历所有 level 和 actor，收集 Landscape / LandscapeProxy
		//ULevel* Level = World->PersistentLevel;
        FLevelExporterFBXNodeNameAdapter NodeNameAdapter;
		for (int32 CurLevelIndex = 0; CurLevelIndex < World->GetNumLevels(); ++CurLevelIndex)
		{
			ULevel* Level = World->GetLevel(CurLevelIndex);
			if (!Level)
			{
                UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Level is Nullptr. CurLevelIndex=%d"), CurLevelIndex);
				continue;
			}
			TArray<AActor*> OutLandscapes;
			for (AActor* Actor : Level->Actors)
			{
				if (!Actor)
				{
					continue;
				}
				if (Actor->IsA(ALandscape::StaticClass()) || Actor->IsA(ALandscapeProxy::StaticClass()))
				{
					OutLandscapes.Add(Actor);
				}
			}
			if (!OutLandscapes.IsEmpty())
			{
                if (!IsHasLandscape)
                {
                    Exporter->CreateDocument();
                    IsHasLandscape = true;
                }

				const bool bExportLevelGeometry = false; // 不额外导出 BSP/world model
				const bool bSaveAnimSeq = false;
				Exporter->ExportLevelMesh(Level, bExportLevelGeometry, OutLandscapes, NodeNameAdapter, bSaveAnimSeq);
			}
		}
        if(IsHasLandscape)
        {
            // 写出到文件
            if (SelectedAssets.Num() > 1 || LocalSaveFilePath.IsEmpty())
            {
                LocalSaveFilePath = UExporter::CurrentFilename.AppendChar('/') + FPaths::GetBaseFilename(FEditorFileUtils::GetFilename(World));
            }
            Exporter->WriteToFile(*LocalSaveFilePath);
            Exporter->CloseDocument();

            UE_LOG(LandscapeToFBX, Log, TEXT("ExportLandscapeToFBX Export landscape To FBX \n  %s"), *LocalSaveFilePath);
        }
    }
    //关闭进度条
    GWarn->EndSlowTask();

    // 释放
    //UnFbx::FFbxExporter::DeleteInstance();
}


//if (UFbxExportOption* AutomatedExportOptions = Exporter->GetAutomatedExportOptionsFbx())
//{
//    ScopedExporterInstance.GetExporter()->SetExportOptionsOverride(AutomatedExportOptions);
//}
//else
//{
//    //Show the fbx export dialog options
//    bool ExportAll = false;
//    ScopedExporterInstance.GetExporter()->FillExportOptions(false, true, UExporter::CurrentFilename, ExportCancel, ExportAll);
//}
//Show the fbx export dialog options