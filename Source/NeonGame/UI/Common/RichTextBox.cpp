// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#include "RichTextBox.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Font.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "DynamicRichTextDecorator.h"
#include "DynamicRichTextLayoutMarshaller.h"
#include "Styling/SlateStyle.h"

#define LOCTEXT_NAMESPACE "UMG"

/////////////////////////////////////////////////////
// URichTextBlock

URichTextBox::URichTextBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	if (!IsRunningDedicatedServer())
	{
		static ConstructorHelpers::FObjectFinder<UFont> RobotoFontObj(TEXT("/Engine/EngineFonts/Roboto"));
		Font = FSlateFontInfo(RobotoFontObj.Object, 12, FName("Regular"));
	}
	Color = FLinearColor::White;
}

void URichTextBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	MyRichTextBlock.Reset();
}

TSharedRef<SWidget> URichTextBox::RebuildWidget()
{
	//+ OnHyperlinkClicked = FSlateHyperlinkRun::FOnClick::CreateStatic(&RichTextHelper::OnBrowserLinkClicked, AsShared());
	//+ FHyperlinkDecorator::Create(TEXT("browser"), OnHyperlinkClicked))
	//+MakeShareable(new FDefaultRichTextDecorator(Font, Color));

	DefaultStyle.SetFont(Font);
	DefaultStyle.SetColorAndOpacity(Color);

	TArray< TSharedRef< class ITextDecorator > > CreatedDecorators;

	for (UDynamicRichTextBlockDecorator* Decorator : Decorators )
	{
		if ( Decorator )
		{
			CreatedDecorators.Add(Decorator->CreateDecorator(Font, Color, this));
		}
	}

	DynamicRichTextMarshaller = FDynamicRichTextLayoutMarshaller::Create(
		CreatedDecorators, &FCoreStyle::Get() );

	FCreateSlateTextLayout CreateSlateTextLayout;
	CreateSlateTextLayout.BindUObject(this, &URichTextBox::CreateDefaultSlateTextLayout);

	MyRichTextBlock =
		SNew(SRichTextBlock)
		.TextStyle(&DefaultStyle)
		.CreateSlateTextLayout(CreateSlateTextLayout)
		.Decorators(CreatedDecorators)
		.Marshaller(DynamicRichTextMarshaller);
	
	return MyRichTextBlock.ToSharedRef(); 
}

void URichTextBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	TAttribute<FText> TextBinding = PROPERTY_BINDING(FText, Text);

	MyRichTextBlock->SetText(TextBinding);

	Super::SynchronizeTextLayoutProperties( *MyRichTextBlock );
}

void URichTextBox::HandleOnHyperlinkClicked(const TArray<FString>& Metadata)
{
	OnHyperlinkClicked.Broadcast(Metadata);
}

#if WITH_EDITOR

const FText URichTextBox::GetPaletteCategory()
{
	return LOCTEXT("Common", "Common");
}

void URichTextBox::OnCreationFromPalette()
{
	SetToolTipText(GetToolTipText().AsCultureInvariant(""));
	Text = Text.AsCultureInvariant("");
	HighLightText = HighLightText.AsCultureInvariant("");
	bIsVariable = false;
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
	Decorators.Add(NewObject<UDynamicRichTextBlockDecorator>(this, NAME_None, RF_Transactional));
}

#endif

void URichTextBox::SetText(const FText& InText)
{
	Text = InText;
	if (MyRichTextBlock.IsValid())
	{
		MyRichTextBlock->SetText(InText);
	}
}

void URichTextBox::SetHighlightText(const FText& InHighlightText)
{
	HighLightText = InHighlightText;
	if (MyRichTextBlock.IsValid())
	{
		MyRichTextBlock->SetHighlightText(InHighlightText);
	}
}

int32 URichTextBox::AppendDynamicTextString(const FString& AppendString)
{
	check(DynamicRichTextMarshaller.IsValid() && TargetTextLayout.IsValid());
	DynamicRichTextMarshaller->SetText(AppendString, *TargetTextLayout.Get());
	// error case: this URichTextBox is used for DebugConsole log monitor to show messages, when any UObject PostLoad output some log ,
	// this delegate will be trigger to notify new log text event; but UObject PostLoad will lock IsRoutingPostLoad, so we cannot rout event safely ??
	if (CanSafelyRouteEvent())  // todo any better way
	{
		OnDynamicTextAppended.Broadcast(AppendString);
	}

	return TargetTextLayout->GetLineCount();
}

void URichTextBox::ClearAllDisplayText()
{
	check(DynamicRichTextMarshaller.IsValid() && TargetTextLayout.IsValid());
	DynamicRichTextMarshaller->ClearDirty();
	TargetTextLayout->ClearLines();
	TargetTextLayout->ClearLineHighlights();
	TargetTextLayout->ClearRunRenderers();
}

void URichTextBox::RemoveFrontTextLines(int32 RemovedLineCount)
{
	check(DynamicRichTextMarshaller.IsValid() && TargetTextLayout.IsValid());

	for (int32 index = 0; index < RemovedLineCount; ++index)
	{
		// FTextLayout not provide the function for removing mutil lines, 
		TargetTextLayout->RemoveLine(0);
	}	
}

TSharedRef< FSlateTextLayout > URichTextBox::CreateDefaultSlateTextLayout(SWidget* InOwner, const FTextBlockStyle& InDefaultTextStyle)
{
	TargetTextLayout = FSlateTextLayout::Create(InOwner, InDefaultTextStyle);
	return TargetTextLayout.ToSharedRef();
}

/////////////////////////////////////////////////////

#undef LOCTEXT_NAMESPACE
