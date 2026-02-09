// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Common/NImage.h"

#include "Widgets/Images/SImage.h"

UNImage::UNImage(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UNImage::SetBrush(const FSlateBrush& InBrush)
{
	if (Brushes.IsValidIndex(CurrentIndex))
	{
		Brushes[CurrentIndex] = InBrush;
	}
	else
	{
		Brushes.Add(InBrush);
		CurrentIndex = Brushes.Num() - 1;
	}

	Super::SetBrush(InBrush);
}

void UNImage::SetBrushes(const TArray<FSlateBrush>& NewBrushes)
{
	Brushes = NewBrushes;
	CurrentIndex = FMath::Clamp(CurrentIndex, 0, Brushes.Num() - 1);
	SynchronizeProperties();
	if (MyImage.IsValid())
	{
		MyImage->InvalidateImage();
	}
}

void UNImage::SetCurrentIndex(const int32 NewIndex)
{
	if (Brushes.IsEmpty()) return;

	const int32 ClampIndex = FMath::Clamp(NewIndex, 0, Brushes.Num() - 1);
	if (CurrentIndex != ClampIndex)
	{
		CurrentIndex = ClampIndex;
		UpdateImageAppearance();
	}
}

void UNImage::UpdateImageAppearance()
{
	if (Brushes.IsValidIndex(CurrentIndex))
	{
		Super::SetBrush(Brushes[CurrentIndex]);
	}
}

void UNImage::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (Brushes.Num() > 0)
	{
		CurrentIndex = FMath::Clamp(CurrentIndex, 0, Brushes.Num() - 1);
		UpdateImageAppearance();
	}
}

// void UNImage::PostEditChangeChainProperty(struct FPropertyChangedChainEvent& PropertyChangedEvent)
// {
// 	Super::PostEditChangeChainProperty(PropertyChangedEvent);
// 	
// 	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
// 	if(PropertyName == GET_MEMBER_NAME_CHECKED(UNImage, CurrentIndex) || PropertyName == GET_MEMBER_NAME_CHECKED(UNImage, Brushes))
// 	{
// 		UpdateImageAppearance();
// 	}
// }
