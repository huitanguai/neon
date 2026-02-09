#include "FResourceCheckNode.h"
#include "PluginBlueprintLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

FString FResourceCheckNode::GetParentDir(const FString& InPath)
{
	int32 Index = 0;
	InPath.FindLastChar(TCHAR('/'), Index);
	if (Index == INDEX_NONE)
	{
		return Root;
	}
	return InPath.Left(Index);
}

bool FResourceCheckNode::AllowModifyPath(const FString& SubDir, bool bIsDirectory)
{
	//只针对本目录生效
	if (!SubDir.StartsWith(Root))
	{
		return true;
	}
	
	//寻找上层目录节点
	if (FResourceCheckNode* PathNode = FindBestMatchedNode(SubDir, bIsDirectory))
	{
		if (bIsDirectory)
		{
			//如果是目录本身，不可修改
			if (SubDir.Equals(PathNode->Path, ESearchCase::IgnoreCase))
			{
				return false;
			}
			//如果是子目录, 根据配置
			else
			{
				return PathNode->bAllowModifyDir;
			}
		}
		else
		{
			FString ParentDir = GetParentDir(SubDir);
			//如果是PathNode下的文件
			if (ParentDir.Equals(PathNode->Path, ESearchCase::IgnoreCase) )
			{
				if (PathNode->bDev)
				{
					return true;
				}
			}
			//是PathNode下面子文件夹的文件
			else
			{
				if (PathNode->bAllowModifyDir)
				{
					return true;
				}
			}
		}
	}
	//not found, skip
	return false;
}

bool FResourceCheckNode::DoesAssetFollowFolderRule(const FString& AssetPath)
{
	if (Root.IsEmpty())
	{
		return true;
	}
	// 只针对本目录生效
	if (!AssetPath.StartsWith(Root))
	{
		return true;
	}

	FResourceCheckNode* PathNode = FindBestMatchedNode(AssetPath, false);
	if (PathNode->bAllowModifyDir || PathNode->bDev)
	{
		return true;
	}
	return false;
}

bool FResourceCheckNode::WhetherToIgnorePrefix(const FString& AssetPath)
{
	if (Root.IsEmpty())
	{
		return true;
	}
	// 只针对本目录生效
	if (!AssetPath.StartsWith(Root))
	{
		return true;
	}

	FResourceCheckNode* PathNode = FindBestMatchedNode(AssetPath, false);
	if (PathNode->bIgnorePrefix)
	{
		return true;
	}
	return false;
}

bool FResourceCheckNode::IsConfigModified(const FString& InConfigPath)
{
	const FDateTime TimeStamp = IFileManager::Get().GetTimeStamp(*InConfigPath);
	if (TimeStamp != FileTimeStamp)
	{
		FileTimeStamp = TimeStamp;
		return true;
	}
	return false;
}

bool FResourceCheckNode::Init(FString InRoot)
{
	FString ContentDir;
	if (InRoot.StartsWith(TEXT("/Game")))
	{
		ContentDir = FPaths::ProjectContentDir();			
	}
	else
	{
		FString PluginName = InRoot;
		PluginName.RemoveAt(0);
		if (!UPluginBlueprintLibrary::GetPluginContentDir(PluginName, ContentDir))
		{
			return false;
		}		
	}
	ConfigPath = ContentDir / TEXT("PathRules") / TEXT("paths.json");
	Root = InRoot;
	
	ConfigPath = FPaths::ConvertRelativePathToFull(ConfigPath);
	
	bInitSuccess = false;
	PathToDir.Empty();
	SubDirectories.Empty();
	Parent = nullptr;
	
	FString FileContents;
	if (!FFileHelper::LoadFileToString(FileContents, *ConfigPath))
	{
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject);
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(FileContents);
	if (FJsonSerializer::Deserialize(Reader, JsonObject))
	{
		ParseDirectory(JsonObject, this, nullptr);

		PathToDir.Add(Path, this);

		bInitSuccess = true;
		return true;
	}

	return false;
}

bool FResourceCheckNode::IsDevelopingResource(const FString& AssetPath)
{
	//寻找上层目录节点
	if (FResourceCheckNode* PathNode = FindBestMatchedNode(AssetPath))
	{
		if (PathNode->bDev)
		{
			return true;
		}
	}
	return false;
}

void FResourceCheckNode::ParseDirectory(TSharedPtr<FJsonObject> JsonObj, FResourceCheckNode* CurrentNode, FResourceCheckNode* ParentNode)
{
	check(CurrentNode);

	if (!ParentNode)
	{
		CurrentNode->Name = Root;
	}
	else
	{
		CurrentNode->Name = JsonObj->GetStringField(TEXT("name"));	
	}

	// 继承Parent属性
	if (ParentNode)
	{
		CurrentNode->bDev = ParentNode->bDev;
		CurrentNode->bAllowModifyDir = ParentNode->bAllowModifyDir;
		CurrentNode->bIgnorePrefix = ParentNode->bIgnorePrefix;

		CurrentNode->bEnableLeafDirModifyByDefault = ParentNode->bEnableLeafDirModifyByDefault;
		CurrentNode->Path = ParentNode->Path + TEXT("/") + CurrentNode->Name;
	}
	else
	{
		CurrentNode->Path = CurrentNode->Name;
	}
	PathToDir.Add(CurrentNode->Path, CurrentNode);
	CurrentNode->Parent = ParentNode;

	JsonObj->TryGetBoolField(TEXT("bDev"), CurrentNode->bDev);
	JsonObj->TryGetBoolField(TEXT("bAllowModifyDir"), CurrentNode->bAllowModifyDir);
	JsonObj->TryGetBoolField(TEXT("bIgnorePrefix"), CurrentNode->bIgnorePrefix);

	JsonObj->TryGetBoolField(TEXT("bEnableLeafDirModifyByDefault"), CurrentNode->bEnableLeafDirModifyByDefault);
	
	const TArray<TSharedPtr<FJsonValue>>* Children = nullptr;
	if (JsonObj->TryGetArrayField(TEXT("children"), Children))
	{
		CurrentNode->SubDirectories.Reserve(Children->Num()); // Prevent reallocation
		for (auto& Child : *Children)
		{
			CurrentNode->SubDirectories.Emplace();
			FResourceCheckNode& ChildNode = CurrentNode->SubDirectories.Last();
			//ChildNode.Parent = CurrentNode;
			ParseDirectory(Child->AsObject(), &ChildNode, CurrentNode);
		}		
	}

	if ((CurrentNode->SubDirectories.Num() == 0 && CurrentNode->bEnableLeafDirModifyByDefault) || CurrentNode->bDev)
	{
		CurrentNode->bAllowModifyDir = true;
	}
}

FResourceCheckNode* FResourceCheckNode::FindBestMatchedNode(const FString& InPath, bool bIsDirectory)
{
	if (!InPath.StartsWith(Root))
	{
		return nullptr;
	}

	FString ParentPath = bIsDirectory ? InPath : GetParentDir(InPath);
	while (ParentPath != Root)
	{
		if (auto* Node = PathToDir.Find(ParentPath))
		{
			return *Node;
		}
		ParentPath = GetParentDir(ParentPath);
	}
	return this;
}

FResourceCheckNode* FResourceCheckNode::FindOrAddByPath(const FString& Path)
{
	static TMap<FString, FResourceCheckNode> Nodes;

	if (!Path.StartsWith(TEXT("/")))
	{
		return nullptr;
	}

	FString RootDir = Path;
	int32 RootDirIndex = Path.Find(TEXT("/"), ESearchCase::IgnoreCase, ESearchDir::FromStart, 1);
	if (RootDirIndex != INDEX_NONE)
	{
		RootDir.LeftInline(RootDirIndex);
	}
	
	FResourceCheckNode* RootNode = Nodes.Find(RootDir);
	if (RootNode && RootNode->IsInit())
	{
		if (RootNode->IsConfigModified(RootNode->ConfigPath))
		{
			if(!RootNode->Init(RootDir))
			{
				UE_LOG(LogTemp, Error, TEXT("FResourceCheckNode::FindOrAddByPath: Failed to initialize %s"), *Path);
			}
		}
	}
	
	if (!RootNode)
	{
		Nodes.Add(RootDir);
		RootNode = Nodes.Find(RootDir);
		if(!RootNode->Init(RootDir))
		{
			UE_LOG(LogTemp, Error, TEXT("FResourceCheckNode::FindOrAddByPath: Failed to initialize %s"), *Path);
		}
	}

	if (RootNode->IsInit())
	{
		return RootNode;
	}

	return nullptr;
}