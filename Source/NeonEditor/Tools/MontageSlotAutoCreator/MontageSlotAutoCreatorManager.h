#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetRegistryModule.h"

class UAnimMontage;
struct FAssetData;

/**
 * 蒙太奇自动插槽管理器
 */
class NEONEDITOR_API FMontageSlotAutoCreatorManager
{
public:
    FMontageSlotAutoCreatorManager();
    ~FMontageSlotAutoCreatorManager();

    void Initialize();
    void Shutdown();

    bool IsInitialized() const { return bIsInitialized; }

private:
    bool bIsInitialized = false;
    FDelegateHandle AssetAddedDelegateHandle;

    void RegisterAssetCallbacks();
    void OnAssetAdded(const FAssetData& AssetData);
    void ProcessNewMontage(UAnimMontage* Montage);
    bool HasNonDefaultSlotConfiguration(UAnimMontage* Montage) const;
    void ApplySlotByNaming(UAnimMontage* Montage, const FString& MontageName);
};