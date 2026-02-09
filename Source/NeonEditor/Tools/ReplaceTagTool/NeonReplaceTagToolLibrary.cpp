// 头文件
#include "CoreMinimal.h"
#include "NeonReplaceTagToolLibrary.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Async/ParallelFor.h"
#include "GameplayTagsManager.h"
#include "GameFramework/Actor.h"
#include "ISourceControlModule.h"
#include "SourceControlOperations.h"
#include "Engine/DataAsset.h"
#include "Misc/MessageDialog.h"
#include "UObject/SavePackage.h"

void UNeonReplaceTagToolLibrary::ReplaceTags(TArray<FAssetData> InAssetDataList, FGameplayTag OldTag, FGameplayTag NewTag)
{
	TSet<const UObject*> VisitedObjects;
	// 获取资产文件路径
	for (const FAssetData& Asset : InAssetDataList)
	{	
		if (ReplaceTagAssetReferenceGameplayTag(Asset.GetAsset(), OldTag.GetTagName(), NewTag, false))
		{
			// 获取资产对象
			if (UObject* AssetPtr = Asset.GetAsset())
			{
				// 标记资产为脏，确保修改被保存
				AssetPtr->MarkPackageDirty();
				
				// 获取资产所在的包
				UPackage* Package = AssetPtr->GetPackage();
				if (Package)
				{
					// 设置保存参数
					FSavePackageArgs SaveArgs;
					SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
					SaveArgs.SaveFlags = SAVE_NoError;
					FString FilePath = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
					
					if (!FilePath.IsEmpty())
					{
						UPackage::SavePackage(Package, nullptr, *FilePath, SaveArgs);
					}
				}
			}
		}
	}
}

TArray<FAssetData> UNeonReplaceTagToolLibrary::GetTagReference(FGameplayTag FindTag)
{
	TArray<FAssetData> AssetsToReplace;
	if (!FindTag.IsValid())
	{
		return AssetsToReplace;
	}


	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetIdentifier> Referencers;
	const FAssetIdentifier TagIdentifier(FGameplayTag::StaticStruct(), FindTag.GetTagName());
	AssetRegistry.GetReferencers(TagIdentifier, Referencers);

	// 把 Referencers 里的包名提取出来
	TSet<FName> TargetPackages;
	TargetPackages.Reserve(Referencers.Num());
	for (const FAssetIdentifier& Ref : Referencers)
	{
		if (!Ref.PackageName.IsNone())
		{
			TargetPackages.Add(Ref.PackageName);
		}
	}

	if (TargetPackages.Num() == 0)
	{
		return AssetsToReplace;
	}

	// 通过包名拿到资产列表（一个包里可能有多个资产）
	for (const FName& PackageName : TargetPackages)
	{
		const FString PackageNameString = PackageName.ToString();
		if (PackageNameString.StartsWith(TEXT("/Engine"), ESearchCase::IgnoreCase) ||
			PackageNameString.StartsWith(TEXT("/Script"), ESearchCase::IgnoreCase))
		{
			continue;
		}

		TArray<FAssetData> Found;
		AssetRegistry.GetAssetsByPackageName(PackageName, Found);
		for (const FAssetData& AssetData : Found)
		{
			if (!AssetData.IsValid() || AssetData.IsRedirector() || (AssetData.GetClass()->IsInA(UWorld::StaticClass())))
			{
				continue;
			}

			AssetsToReplace.Add(AssetData);
		}
	}
	
	return AssetsToReplace;
}

void UNeonReplaceTagToolLibrary::FindTagPaths(TArray<FString>& OutTagReferences, TArray<FAssetData>& OutAssetDataList, TArray<FName> HandlePaths, FGameplayTag FindTag)
{
    if (!FindTag.IsValid())
    {
        return;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

    // 只处理可能包含GameplayTag的资产类型
    TSet<UClass*> SupportedClassSet;
    SupportedClassSet.Add(UDataTable::StaticClass());
    SupportedClassSet.Add(UBlueprint::StaticClass());
    SupportedClassSet.Add(UActorComponent::StaticClass());
    SupportedClassSet.Add(UScriptStruct::StaticClass());
    SupportedClassSet.Add(UDataAsset::StaticClass());
	// SupportedClassSet.Add(UWorld::StaticClass());

    // 搜索所有指定路径下的资产
    TArray<FAssetData> AssetDataList;
    for (const FName& Path : HandlePaths)
    {
        AssetRegistry.GetAssetsByPath(Path, AssetDataList, true);
    }

    // 过滤资产类型
    TArray<FAssetData> FilteredAssetDataList;
    for (const FAssetData& AssetData : AssetDataList)
    {
    	for (UClass* Class : SupportedClassSet)
    	{
    		if (AssetData.GetClass() && AssetData.GetClass()->IsChildOf(Class))
    		{
    			FilteredAssetDataList.Add(AssetData);
    			break;
    		}
    	}
    }

	TSet<const UObject*> VisitedObjects;
	// 获取资产文件路径
	for (const FAssetData& Asset : FilteredAssetDataList)
	{
		if (!ReplaceTagAssetReferenceGameplayTag(
			Asset.GetAsset(), 
			FindTag.GetTagName(), 
			FGameplayTag::EmptyTag, 
			true))
		{
			continue;
		}
        
		FString AssetPath = Asset.GetSoftObjectPath().ToString();
		FString PackagePath = Asset.PackagePath.ToString();
		FString AssetName = Asset.AssetName.ToString();
        
		OutTagReferences.Add(AssetPath);
		OutAssetDataList.Add(Asset);
	}
}

bool UNeonReplaceTagToolLibrary::ReplaceTagAssetReferenceGameplayTag(
	UObject* AssetObject,
	const FName OldTagName, 
	FGameplayTag NewTag, 
	bool bOnlyFind)
{
	if (!AssetObject)
	{
		return false;
	}

	{
		TSet<const UObject*> Visited;
		if (ReplaceTagObjectContainGameplayTag(AssetObject, OldTagName, AssetObject, Visited, NewTag, bOnlyFind))
		{
			return true;
		}
	}
	
	if (UDataTable* DataTable = Cast<UDataTable>(AssetObject))
	{
		bool bResult = false;
		if (const UScriptStruct* RowStruct = DataTable->GetRowStruct())
		{
			const TArray<FName> RowNames = DataTable->GetRowNames();
			TSet<const UObject*> Visited;
			
			for (const FName& RowName : RowNames)
			{
				uint8* RowData = DataTable->FindRowUnchecked(RowName);
				if (!RowData)
				{
					continue;
				}
				
				for (TFieldIterator<FProperty> It(RowStruct, EFieldIteratorFlags::IncludeSuper); It; ++It)
				{
					FProperty* Property = *It;
					void* ValuePtr = Property->ContainerPtrToValuePtr<void>(RowData);

					if (ReplaceTagPropertyValueContainGameplayTag(Property, ValuePtr, OldTagName, DataTable, Visited, NewTag, bOnlyFind))
					{
						if (bOnlyFind)
						{
							return true;
						}
						
						bResult = true;
					}
				}
			}
		}
		
		return bResult;
	}

	if (UBlueprint* Blueprint = Cast<UBlueprint>(AssetObject))
	{
		if (UClass* GeneratedClass = Blueprint->GeneratedClass)
		{
			if (UObject* CDO = GeneratedClass->GetDefaultObject(false))
			{
				TSet<const UObject*> Visited;
				if (ReplaceTagObjectContainGameplayTag(CDO, OldTagName, CDO, Visited, NewTag, bOnlyFind))
				{
					return true;
				}
			}
		}
	}
	
	return false;
}


bool UNeonReplaceTagToolLibrary::ReplaceTagObjectContainGameplayTag(
	UObject* Object, 
	const FName OldTagTagName, 
	UObject* RootObject, 
	TSet<const UObject*>& VisitedObjects, 
	FGameplayTag NewTag, 
	bool bOnlyFind)
{
	if (!Object)
	{
		return false;
	}

	if (VisitedObjects.Contains(Object))
	{
		return false;
	}
	VisitedObjects.Add(Object);

	UClass* Class = Object->GetClass();
	if (!Class)
	{
		return false;
	}
	
	bool bResult = false;
	for (TFieldIterator<FProperty> It(Class, EFieldIteratorFlags::IncludeSuper); It; ++It)
	{
		FProperty* Property = *It;
		void* ValuePtr = Property->ContainerPtrToValuePtr<void>(Object);

		if (ReplaceTagPropertyValueContainGameplayTag(Property, ValuePtr, OldTagTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
		{
			if (bOnlyFind)
			{
				return true;
			}
			
			bResult = true;
		}
	}

	return bResult;
}

bool UNeonReplaceTagToolLibrary::ReplaceTagPropertyValueContainGameplayTag(
	FProperty* Property,
	void* ValuePtr,
	const FName OldTagName,
	UObject* RootObject,
	TSet<const UObject*>& VisitedObjects,
	FGameplayTag NewTag, 
	bool bOnlyFind
	)
{
	if (!Property || !ValuePtr)
	{
		return false;
	}

	if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
	{
		UScriptStruct* Struct = StructProp->Struct;
		if (!Struct)
		{
			return false;
		}

		if (Struct == TBaseStructure<FGameplayTag>::Get())
		{
			FGameplayTag* TagPtr = static_cast<FGameplayTag*>(ValuePtr);
			if (TagPtr && (TagPtr->GetTagName() == OldTagName))
			{
				if (bOnlyFind)
				{
					return true;
				}
				
				*TagPtr = NewTag;
				return true;
			}
			
			return false;
		}

		if (Struct == TBaseStructure<FGameplayTagContainer>::Get())
		{
			FGameplayTagContainer* ContainerPtr = static_cast<FGameplayTagContainer*>(ValuePtr);
			
			if (!ContainerPtr)
			{
				return false;
			}

			const FGameplayTag Requested = UGameplayTagsManager::Get().RequestGameplayTag(OldTagName, false);
			if (Requested.IsValid())
			{
				if (ContainerPtr->HasTag(Requested))
				{
					if (bOnlyFind)
					{
						return true;
					}
					
					ContainerPtr->RemoveTag(Requested);
					ContainerPtr->AddTag(NewTag);
					return true;
				}
				
				return false;
			}
			return false;
		}

		// Recurse into any other struct type
		bool bResult = false;
		for (TFieldIterator<FProperty> It(Struct, EFieldIteratorFlags::IncludeSuper); It; ++It)
		{
			FProperty* InnerProp = *It;
			void* InnerValuePtr = InnerProp->ContainerPtrToValuePtr<void>(ValuePtr);
			if (ReplaceTagPropertyValueContainGameplayTag(InnerProp, InnerValuePtr, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
			{
				if (bOnlyFind)
				{
					return true;
				}
				
				bResult = true;
			}
		}

		return bResult;
	}

	if (FArrayProperty* ArrayProp = CastField<FArrayProperty>(Property))
	{
		bool bResult = false;
		FScriptArrayHelper ArrayHelper(ArrayProp, ValuePtr);
		for (int32 Index = 0; Index < ArrayHelper.Num(); ++Index)
		{
			void* ElementPtr = ArrayHelper.GetRawPtr(Index);
			if (ReplaceTagPropertyValueContainGameplayTag(ArrayProp->Inner, ElementPtr, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
			{	
				if (bOnlyFind)
				{
					return true;
				}
				
				bResult = true;
			}
		}
		
		return bResult;
	}

	if (FSetProperty* SetProp = CastField<FSetProperty>(Property))
	{
		bool bResult = false;
		FScriptSetHelper SetHelper(SetProp, ValuePtr);
		for (int32 Index = 0; Index < SetHelper.GetMaxIndex(); ++Index)
		{
			if (!SetHelper.IsValidIndex(Index))
			{
				continue;
			}

			void* ElementPtr = SetHelper.GetElementPtr(Index);
			if (ReplaceTagPropertyValueContainGameplayTag(SetProp->ElementProp, ElementPtr, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
			{
				if (bOnlyFind)
				{
					return true;
				}
				
				bResult = true;
			}
		}
		
		return bResult;
	}

	if (FMapProperty* MapProp = CastField<FMapProperty>(Property))
	{
		bool bResult = false;
		FScriptMapHelper MapHelper(MapProp, ValuePtr);
		for (int32 Index = 0; Index < MapHelper.GetMaxIndex(); ++Index)
		{
			if (!MapHelper.IsValidIndex(Index))
			{
				continue;
			}

			void* KeyPtr = MapHelper.GetKeyPtr(Index);
			void* ValPtr = MapHelper.GetValuePtr(Index);

			if (ReplaceTagPropertyValueContainGameplayTag(MapProp->KeyProp, KeyPtr, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
			{
				if (bOnlyFind)
				{
					return true;
				}
				bResult = true;
			}
			
			if (ReplaceTagPropertyValueContainGameplayTag(MapProp->ValueProp, ValPtr, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind))
			{
				if (bOnlyFind)
				{
					return true;
				}
				bResult = true;
			}
		}
		
		return bResult;
	}

	if (FObjectPropertyBase* ObjectProp = CastField<FObjectPropertyBase>(Property))
	{
		UObject* ChildObject = ObjectProp->GetObjectPropertyValue(ValuePtr);
		if (!ChildObject)
		{
			return false;
		}

		const bool bIsInstanced =
			Property->HasAnyPropertyFlags(CPF_InstancedReference) ||
			Property->HasAnyPropertyFlags(CPF_ContainsInstancedReference);

		const bool bIsInsideRoot = RootObject && ChildObject->IsIn(RootObject);

		if (bIsInstanced || bIsInsideRoot)
		{
			return ReplaceTagObjectContainGameplayTag(ChildObject, OldTagName, RootObject, VisitedObjects, NewTag, bOnlyFind);
		}

		return false;
	}

	return false;
}

bool UNeonReplaceTagToolLibrary::CheckoutFilesWithUE(const TArray<FAssetData>& InAssetDataList, bool bShowConfirmation)
{
	if (!ISourceControlModule::Get().IsEnabled())
	{
		return false;
	}

	// 过滤掉空路径
	TArray<FString> ValidFilePaths;
	for (const FAssetData& Asset : InAssetDataList)
	{
		ValidFilePaths.Add(GetAssetAbsoluteFilename(Asset));
	}

	if (ValidFilePaths.Num() == 0)
	{
		return false;
	}

	ISourceControlProvider& Provider = ISourceControlModule::Get().GetProvider();

	// 转换为绝对路径
	TArray<FString> AbsoluteFilePaths;
	for (const FString& FilePath : ValidFilePaths)
	{
		const FString AbsolutePath = FPaths::ConvertRelativePathToFull(FilePath);
		AbsoluteFilePaths.Add(AbsolutePath);
	}

	// 更新文件状态
	Provider.Execute(ISourceControlOperation::Create<FUpdateStatus>(), AbsoluteFilePaths, EConcurrency::Synchronous);

	// 过滤出需要签出的文件
	TArray<FString> FilesToCheckout;
	for (const FString& AbsolutePath : AbsoluteFilePaths)
	{
		const FSourceControlStatePtr State = Provider.GetState(AbsolutePath, EStateCacheUsage::ForceUpdate);
		if (State.IsValid() && !State->IsCheckedOut() && !State->IsAdded() && !State->IsCheckedOutOther())
		{
			FilesToCheckout.Add(AbsolutePath);
		}
	}

	if (FilesToCheckout.Num() == 0)
	{
		return false;
	}

	// 显示确认对话框
	if (bShowConfirmation)
	{
		// 构建包含文件列表的消息
		FString MessageText = FString::Printf(TEXT("确定要签出并保存以下 %d 个文件吗？\n\n"), FilesToCheckout.Num());
		for (const FString& FilePath : FilesToCheckout)
		{
			MessageText += FilePath + TEXT("\n");
		}
		
		FText Message = FText::FromString(MessageText);
		FText Title = NSLOCTEXT("TestEditorTool", "CheckoutAndSaveConfirmationTitle", "签出并保存确认");
		
		EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, Message, &Title);
		if (Result != EAppReturnType::Yes)
		{
			return false;
		}
	}

	// 执行签出操作
	const ECommandResult::Type Result = Provider.Execute(ISourceControlOperation::Create<FCheckOut>(), FilesToCheckout, EConcurrency::Synchronous);
	return Result == ECommandResult::Succeeded;
}

FString UNeonReplaceTagToolLibrary::GetAssetAbsoluteFilename(const FAssetData& Asset)
{
	const FString LongPackageName = Asset.PackageName.ToString(); // 例如: /Game/Foo/Bar/MyAsset

	// 大多数资产是 .uasset
	FString Filename = FPackageName::LongPackageNameToFilename(
		LongPackageName,
		FPackageName::GetAssetPackageExtension()
	);

	// 地图是 .umap（如果你也会遍历到地图，做个兜底）
	if (!FPaths::FileExists(Filename))
	{
		const FString MapFilename = FPackageName::LongPackageNameToFilename(
			LongPackageName,
			FPackageName::GetMapPackageExtension()
		);

		if (FPaths::FileExists(MapFilename))
		{
			Filename = MapFilename;
		}
	}

	return FPaths::ConvertRelativePathToFull(Filename);
}


void UNeonReplaceTagToolLibrary::LoadAssetsByPackageNamesIsMultiline(FString PackageNameMultiline, TArray<FAssetData>& OutAssets)
{
	TArray<FString> PackageNames;
	PackageNameMultiline.ParseIntoArrayLines(PackageNames, /*bCullEmpty*/ true);
	
	LoadAssetsByPackageNames(PackageNames, OutAssets);
}

void UNeonReplaceTagToolLibrary::LoadAssetsByPackageNames(const TArray<FString>& PackageNames, TArray<FAssetData>& OutAssets)
{
	FAssetRegistryModule& AssetRegistryModule =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	for (FString Pkg : PackageNames)
	{
		Pkg = Pkg.TrimStartAndEnd(); // 你贴的每行前面有空格，先Trim很关键
		if (Pkg.IsEmpty())
		{
			continue;
		}

		TArray<FAssetData> Found;
		AssetRegistry.GetAssetsByPackageName(FName(*Pkg), Found);

		// 一个Package里可能不止一个资产；大多数情况下 Found.Num()==1
		OutAssets.Append(Found);
	}
}
