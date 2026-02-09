// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Image.h"
#include "NImage.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNImage : public UImage
{
	GENERATED_BODY()
	
public:
	UNImage(const FObjectInitializer& ObjectInitializer);
	virtual void SetBrush(const FSlateBrush& InBrush) override;
	
public:
	UFUNCTION(BlueprintCallable, Category="NImage")
	void SetBrushes(const TArray<FSlateBrush>& NewBrushes);
	
	UFUNCTION(BlueprintCallable, Category = "NImage")
	const TArray<FSlateBrush>& GetBrushes() const { return Brushes; }

	UFUNCTION(BlueprintCallable, Category = "NImage")
	void SetCurrentIndex(const int32 NewIndex);

	UFUNCTION(BlueprintCallable, Category = "NImage")
	int32 GetCurrentIndex() const { return CurrentIndex; }
	
private:
	void UpdateImageAppearance();

protected:
	virtual void SynchronizeProperties() override;
	
// #if WITH_EDITOR
// 	virtual void PostEditChangeChainProperty(struct FPropertyChangedChainEvent& PropertyChangedEvent) override;
// #endif
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	int32 CurrentIndex;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	TArray<FSlateBrush> Brushes;
};
