#include "MontageSlotAutoCreatorManager.h"
#include "Animation/AnimMontage.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/Engine.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "NeonEditor.h"
#include "Editor.h"
#include "Library/VAT_Montage.h"
#include "Tools/ToolsSettings/ToolsGeneralSettings.h"
#include "Tools/MontageSlotAutoCreator/MontageAutoSlotDataAsset.h"
#include "TimerManager.h"

FMontageSlotAutoCreatorManager::FMontageSlotAutoCreatorManager()
{
    bIsInitialized = false;
}

FMontageSlotAutoCreatorManager::~FMontageSlotAutoCreatorManager()
{
    Shutdown();
}

void FMontageSlotAutoCreatorManager::Initialize()
{
    if (bIsInitialized)
    {
        return;
    }

    if (!FModuleManager::Get().IsModuleLoaded("AssetRegistry"))
    {
        return;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

    if (AssetRegistry.IsLoadingAssets())
    {
        AssetRegistry.OnFilesLoaded().AddLambda([this]()
        {
            RegisterAssetCallbacks();
        });
    }
    else
    {
        if (GEditor)
        {
            GEditor->GetTimerManager()->SetTimerForNextTick([this]()
            {
                RegisterAssetCallbacks();
            });
        }
        else
        {
            RegisterAssetCallbacks();
        }
    }

    bIsInitialized = true;
}

void FMontageSlotAutoCreatorManager::RegisterAssetCallbacks()
{
    if (!bIsInitialized || !FModuleManager::Get().IsModuleLoaded("AssetRegistry"))
    {
        return;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

    if (AssetAddedDelegateHandle.IsValid())
    {
        AssetRegistry.OnAssetAdded().Remove(AssetAddedDelegateHandle);
    }

    AssetAddedDelegateHandle = AssetRegistry.OnAssetAdded().AddRaw(this, &FMontageSlotAutoCreatorManager::OnAssetAdded);
}

void FMontageSlotAutoCreatorManager::Shutdown()
{
    if (!bIsInitialized)
    {
        return;
    }

    bIsInitialized = false;

    if (FModuleManager::Get().IsModuleLoaded("AssetRegistry"))
    {
        FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
        IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

        if (AssetAddedDelegateHandle.IsValid())
        {
            AssetRegistry.OnAssetAdded().Remove(AssetAddedDelegateHandle);
            AssetAddedDelegateHandle.Reset();
        }
    }
}

void FMontageSlotAutoCreatorManager::OnAssetAdded(const FAssetData& AssetData)
{
    if (!bIsInitialized)
    {
        return;
    }

    const UToolsGeneralSettings* Settings = GetDefault<UToolsGeneralSettings>();
    if (!Settings || !Settings->bEnableMontageAutoSlot)
    {
        return;
    }

    if (AssetData.AssetClassPath != UAnimMontage::StaticClass()->GetClassPathName())
    {
        return;
    }

    if (GEditor)
    {
        FAssetData AssetDataCopy = AssetData;
        GEditor->GetTimerManager()->SetTimerForNextTick([this, AssetDataCopy]()
        {
            if (!bIsInitialized)
            {
                return;
            }

            UObject* AssetObject = AssetDataCopy.GetAsset();
            if (!AssetObject)
            {
                return;
            }

            UAnimMontage* Montage = Cast<UAnimMontage>(AssetObject);
            if (Montage)
            {
                ProcessNewMontage(Montage);
            }
        });
    }
}

void FMontageSlotAutoCreatorManager::ProcessNewMontage(UAnimMontage* Montage)
{
    if (!Montage)
    {
        return;
    }

    if (HasNonDefaultSlotConfiguration(Montage))
    {
        UE_LOG(LogNeonEditor, Verbose, TEXT("蒙太奇 '%s' 已有插槽配置，跳过自动设置"), *Montage->GetName());
        return;
    }

    FString MontageName = Montage->GetName();
    ApplySlotByNaming(Montage, MontageName);
}

bool FMontageSlotAutoCreatorManager::HasNonDefaultSlotConfiguration(UAnimMontage* Montage) const
{
    if (!Montage)
    {
        return false;
    }

    if (Montage->SlotAnimTracks.Num() == 0)
    {
        return false;
    }

    for (const FSlotAnimationTrack& SlotTrack : Montage->SlotAnimTracks)
    {
        if (SlotTrack.SlotName != FName("DefaultSlot") && SlotTrack.SlotName != NAME_None)
        {
            return true;
        }
    }

    return false;
}

void FMontageSlotAutoCreatorManager::ApplySlotByNaming(UAnimMontage* Montage, const FString& MontageName)
{
    if (!Montage)
    {
        return;
    }

    FName TargetSlotName = NAME_None;

    const UToolsGeneralSettings* Settings = GetDefault<UToolsGeneralSettings>();
    if (Settings && !Settings->MontageAutoSlotDataAsset.IsNull())
    {
        UMontageAutoSlotDataAsset* SlotDataAsset = Settings->MontageAutoSlotDataAsset.LoadSynchronous();
        if (SlotDataAsset)
        {
            USkeleton* MontageSkeletonRaw = Montage->GetSkeleton();
            TargetSlotName = SlotDataAsset->GetValidatedSlotName(MontageName, MontageSkeletonRaw);

            if (TargetSlotName == NAME_None)
            {
                TargetSlotName = SlotDataAsset->DefaultSlotName;
            }
        }
    }

    // 如果没有匹配到插槽，尝试使用 FullBodySlot，如果骨架中没有则使用 DefaultSlot
    if (TargetSlotName == NAME_None)
    {
        USkeleton* MontageSkeletonRaw = Montage->GetSkeleton();

        // 优先尝试 FullBodySlot
        FName FullBodySlotName = FName("FullBodySlot");
        bool bHasFullBodySlot = false;

        if (MontageSkeletonRaw)
        {
            const TArray<FAnimSlotGroup>& SlotGroups = MontageSkeletonRaw->GetSlotGroups();
            for (const FAnimSlotGroup& SlotGroup : SlotGroups)
            {
                for (const FName& GroupSlotName : SlotGroup.SlotNames)
                {
                    if (GroupSlotName == FullBodySlotName)
                    {
                        bHasFullBodySlot = true;
                        break;
                    }
                }
                if (bHasFullBodySlot)
                {
                    break;
                }
            }
        }

        // 如果骨架中有 FullBodySlot 则使用，否则回退到 DefaultSlot
        TargetSlotName = bHasFullBodySlot ? FullBodySlotName : FName("DefaultSlot");

        if (!bHasFullBodySlot)
        {
            UE_LOG(LogNeonEditor, Warning, TEXT("蒙太奇 '%s' 的骨架中没有 FullBodySlot，回退到 DefaultSlot"), *MontageName);
        }
    }

    if (TargetSlotName != NAME_None)
    {
        try
        {
            if (!IsValid(Montage))
            {
                UE_LOG(LogNeonEditor, Warning, TEXT("蒙太奇 '%s' 在处理时已无效"), *MontageName);
                return;
            }

            TArray<FName> SlotNames;
            SlotNames.Add(TargetSlotName);

            UVAT_Montage::OnReplaceMontageSlots(Montage, SlotNames);

            // 显示通知
            if (TargetSlotName == FName("DefaultSlot"))
            {
                // DefaultSlot 警告通知
                FText NotificationText = FText::FromString(
                    FString::Printf(TEXT("警告：蒙太奇 '%s' 使用了 DefaultSlot！请修改为合适的插槽"),
                                  *MontageName)
                );

                FNotificationInfo Info(NotificationText);
                Info.FadeInDuration = 0.3f;
                Info.ExpireDuration = 5.0f;
                Info.FadeOutDuration = 0.5f;
                Info.bUseThrobber = false;
                Info.bUseSuccessFailIcons = true;
                Info.bUseLargeFont = true;

                FSlateNotificationManager::Get().AddNotification(Info)->SetCompletionState(SNotificationItem::CS_Fail);
            }
            else if (TargetSlotName != FName("FullBodySlot"))
            {
                // 非默认插槽的成功通知
                FText NotificationText = FText::FromString(
                    FString::Printf(TEXT("自动为蒙太奇 '%s' 设置Slot: '%s'"),
                                  *MontageName,
                                  *TargetSlotName.ToString())
                );

                FNotificationInfo Info(NotificationText);
                Info.FadeInDuration = 0.3f;
                Info.ExpireDuration = 3.0f;
                Info.FadeOutDuration = 0.5f;
                Info.bUseThrobber = false;
                Info.bUseSuccessFailIcons = true;
                Info.bUseLargeFont = false;

                FSlateNotificationManager::Get().AddNotification(Info)->SetCompletionState(SNotificationItem::CS_Success);
            }

            UE_LOG(LogNeonEditor, Log, TEXT("蒙太奇 '%s' -> '%s'"),
                   *MontageName, *TargetSlotName.ToString());
        }
        catch (...)
        {
            UE_LOG(LogNeonEditor, Error, TEXT("蒙太奇 '%s' 插槽设置失败"), *MontageName);
        }
    }
}