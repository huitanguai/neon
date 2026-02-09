#pragma once

#include "CoreMinimal.h"
#include "AssetActionUtility.h"
#include "Animation/AnimSequence.h"
#include "SourceFileUtility.generated.h"

/**
 * 动画序列源文件名修改工具
 */
UCLASS(Blueprintable)
class NEONEDITOR_API USourceFileUtility : public UAssetActionUtility
{
	GENERATED_BODY()

public:
	/**
	 * 设置动画序列的源文件名
	 * @param AnimSequence 要修改的动画序列
	 * @param NewSourceFilename 新的源文件名
	 */
	UFUNCTION(BlueprintCallable, Category = "Animation Tools")
	void SetAnimSequenceSourceFilename(UAnimSequence* AnimSequence, const FString& NewSourceFilename);

	/**
	 * 获取动画序列的源文件名
	 * @param AnimSequence 要获取源文件名的动画序列
	 * @return 完整的源文件名
	 */
	UFUNCTION(BlueprintCallable, Category = "Animation Tools")
	FString GetAnimSequenceSourceFilename(UAnimSequence* AnimSequence);

	/**
	 * 获取动画序列源文件的目录路径
	 * @param AnimSequence 要获取目录路径的动画序列
	 * @return 源文件的目录路径（不包含文件名）
	 */
	UFUNCTION(BlueprintCallable, Category = "Animation Tools")
	FString GetAnimSequenceSourceDirectory(UAnimSequence* AnimSequence);

	/**
	 * 重定向动画序列的源文件名到新目录
	 * @param AnimSequence 要修改的动画序列
	 * @param NewDirectory 新的目录路径（前缀）
	 */
	UFUNCTION(BlueprintCallable, Category = "Animation Tools")
	void RedirectAnimSequenceSourceFilename(UAnimSequence* AnimSequence, const FString& NewDirectory);

	/**
	 * 基于UE资产路径重定向动画序列的源文件名
	 * @param AnimSequence 要修改的动画序列
	 * @param CustomPrefix 自定义前缀路径（如：C:/ArtResource/）
	 */
	UFUNCTION(BlueprintCallable, Category = "Animation Tools")
	void RedirectAnimSequenceSourceFilenameFromAsset(UAnimSequence* AnimSequence, const FString& CustomPrefix);
}; 