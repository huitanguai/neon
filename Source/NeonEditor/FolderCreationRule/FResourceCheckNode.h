#pragma once
#include "CoreMinimal.h"

/*
 * 资源检测节点，每一个节点对应一个目录或者资源
 */
struct FResourceCheckNode
{
	// 根目录 Content 或者 Plugin Content
	FString Root;
	
	// 文件名或者文件夹名
	FString Name;

	// 配置文件路径
	FString ConfigPath;

	// 是否是文件夹
	bool bIsFolder = true;

	// 测试资源或者正式资源
	bool bDev = false;

	bool bIgnorePrefix = false;

#pragma region 目录和文件上传限制
	bool bAllowModifyDir = true;

	//if dir is the leaf, set bAllowModifyFile and bAllowModifyDir true to simplify config
	bool bEnableLeafDirModifyByDefault = false;

	// 根据时间戳检测paths.json是否修改
	FDateTime FileTimeStamp;
#pragma endregion

#pragma region Runtime
	// 子文件夹
	TArray<FResourceCheckNode> SubDirectories;
	FString Path;
	// 存储所有文件/文件夹路径对应的节点
	TMap<FString, FResourceCheckNode*> PathToDir;
	FResourceCheckNode* Parent = nullptr;
#pragma endregion
	
	// 返回父目录，最上层的为 “/Game”
	FString GetParentDir(const FString& InPath);

	// L"/Game/NewMap.NewMap"
	bool AllowModifyPath(const FString& SubDir, bool bIsDirectory = false);

	// 资产是否符合目录规则 即Path.json中是否配置了该目录
	bool DoesAssetFollowFolderRule(const FString& AssetPath);

	// 是否忽略前缀检查
	bool WhetherToIgnorePrefix(const FString& AssetPath);

	// 配置文件是否被修改
	bool IsConfigModified(const FString& InConfigPath);

	bool IsInit() { return bInitSuccess; }

	// 是否是开发资源或者目录。开发资源除了不能被正式资源引用，无其他限制
	bool IsDevelopingResource(const FString& AssetPath);
	
	FResourceCheckNode* FindBestMatchedNode(const FString& InPath, bool bIsDirectory = false);

	// 调用入口 每次右键创建文件夹时调用该函数
	static FResourceCheckNode* FindOrAddByPath(const FString& Path);
	
private:
	void ParseDirectory(TSharedPtr<class FJsonObject> JsonObj, FResourceCheckNode* CurrentNode, FResourceCheckNode* ParentNode);

	//FRCDirectoryNode() = default;
	bool Init(FString InRoot);
	bool bInitSuccess = false;
};
