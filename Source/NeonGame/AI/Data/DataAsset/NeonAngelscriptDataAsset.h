#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NeonAngelscriptDataAsset.generated.h"


// 支持Postchange的AS的DA父类，用于编辑器状态下as打开da和修改da的时候有回调，方便校验错误
UCLASS(BlueprintType)
class NEONGAME_API UNeonAngelscriptDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:


#if WITH_EDITORONLY_DATA
private:
	FDelegateHandle DelegateHandle;

#endif //WITH_EDITORONLY_DATA

public:
	UNeonAngelscriptDataAsset();
	~UNeonAngelscriptDataAsset();

#if WITH_EDITOR

public:
	void OnAssetEditorOpened(UObject* OpenObject);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void K2_OnPostEditChangeProperty();

	void OnPostEditChangeProperty();

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;


#endif //WITH_EDITOR
};