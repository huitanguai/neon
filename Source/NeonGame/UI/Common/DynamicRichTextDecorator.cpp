
#include "DynamicRichTextDecorator.h"
#include "UObject/SoftObjectPtr.h"
#include "Rendering/DrawElements.h"
#include "Framework/Text/SlateTextRun.h"
#include "Brushes/SlateImageBrush.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Framework/Text/SlateImageRun.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SlateMaterialBrush.h"
#include "Engine/Texture2D.h"
#include "RichTextBox.h"

class FDefaultRichTextRun : public FSlateTextRun
{
public:
	FDefaultRichTextRun(UDynamicRichTextBlockDecorator* InDecorator, const TSharedRef<FTextLayout>& InTextLayout, const FRunInfo& InRunInfo, const TSharedRef< const FString >& InText, const FTextBlockStyle& InStyle, const FTextRange& InRange)
		: FSlateTextRun(InRunInfo, InText, InStyle, InRange)
		, TextLayout(InTextLayout)
		, Decorator(InDecorator)
	{
	}
	virtual int32 OnPaint(const FPaintArgs& Args,
		const FTextArgs& TextArgs,
		const FGeometry& AllottedGeometry,
		const FSlateRect& ClippingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override
	{
		UDynamicRichTextBlockDecorator* RichBlock = Decorator.Get();
		if (RichBlock && RichBlock->bReveal)
		{
			const TArray< FTextLayout::FLineView >& Views = TextLayout->GetLineViews();

			int32 AbsoluteBeginIndex = 0;
			for (int32 i = 0; i < Views.Num(); i++)
			{
				if (Views[i].ModelIndex == TextArgs.Line.ModelIndex)
				{
					break;
				}

				AbsoluteBeginIndex += Views[i].Range.Len();
			}

			if (AbsoluteBeginIndex < RichBlock->RevealedIndex)
			{
				// compute the resulting color
				FLinearColor TextColor = InWidgetStyle.GetColorAndOpacityTint() * Style.ColorAndOpacity.GetColor(InWidgetStyle);

				FVector2D BlockOffset = TextArgs.Block->GetLocationOffset();

				const FTextRange BlockRange = TextArgs.Block->GetTextRange();
				const float InverseScale = Inverse(AllottedGeometry.Scale);
				const ESlateDrawEffect DrawEffects = bParentEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;

				int32 EndIndex = FMath::Clamp(RichBlock->RevealedIndex - AbsoluteBeginIndex, BlockRange.BeginIndex, BlockRange.EndIndex);

				// Draw the text itself
				FSlateDrawElement::MakeText(
					OutDrawElements,
					++LayerId,
					AllottedGeometry.ToPaintGeometry(TransformVector(InverseScale, TextArgs.Block->GetSize()), FSlateLayoutTransform(TransformPoint(InverseScale, BlockOffset))),
					Text.Get(),
					BlockRange.BeginIndex,
					EndIndex,
					Style.Font,
					DrawEffects,
					TextColor
				);
			}
		}
		else
		{
			FSlateTextRun::OnPaint(Args, TextArgs, AllottedGeometry, ClippingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
		}

		return LayerId;
	}

private:
	const TSharedRef<FTextLayout> TextLayout;
	TWeakObjectPtr<UDynamicRichTextBlockDecorator> Decorator;
};
/////////////////////////////////////////////////////
// FDynamicRichTextDecorator

FDynamicRichTextDecorator::FDynamicRichTextDecorator(UDynamicRichTextBlockDecorator* InDecorator, const FSlateFontInfo& InDefaultFont, const FLinearColor& InDefaultColor)
	: DefaultFont(InDefaultFont)
	, DefaultColor(InDefaultColor)
	, Decorator(InDecorator)
{
	DecoratorsImplFuncMap.Add(TEXT("span"), &FDynamicRichTextDecorator::RichTextCreateImpl);
	DecoratorsImplFuncMap.Add(TEXT("img"), &FDynamicRichTextDecorator::ImageCreateImpl);
	DecoratorsImplFuncMap.Add(TEXT("a"), &FDynamicRichTextDecorator::HyperlinkCreateImpl);
}

FDynamicRichTextDecorator::~FDynamicRichTextDecorator()
{
}

bool FDynamicRichTextDecorator::Supports(const FTextRunParseResults& RunParseResult, const FString& Text) const
{
	//return ( RunParseResult.Name == TEXT("span") || RunParseResult.Name == TEXT("img"));
	return DecoratorsImplFuncMap.Find(RunParseResult.Name) != nullptr;
}

TSharedRef<ISlateRun> FDynamicRichTextDecorator::Create(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style)
{
	DecoratorCreateImplFunc* implFunc = DecoratorsImplFuncMap.Find(RunParseResult.Name);
	UE_CLOG(implFunc == nullptr, LogExec, Error, TEXT("unsupported decorator tag=%s!"), *RunParseResult.Name);

	LastCreatedTextBlockStyle = FTextBlockStyle::GetDefault();
	return (this->*(*implFunc))(TextLayout, RunParseResult, OriginalText, InOutModelText, Style);
}

TSharedRef<ISlateRun> FDynamicRichTextDecorator::RichTextCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style)
{
	FRunInfo RunInfo(RunParseResult.Name);
	for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
	{
		RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.EndIndex - Pair.Value.BeginIndex));
	}

	FTextRange ModelRange;
	ModelRange.BeginIndex = InOutModelText->Len();
	*InOutModelText += OriginalText.Mid(RunParseResult.ContentRange.BeginIndex, RunParseResult.ContentRange.EndIndex - RunParseResult.ContentRange.BeginIndex);
	ModelRange.EndIndex = InOutModelText->Len();

	CreateTextBlockStyleFromRunInfo(RunInfo, LastCreatedTextBlockStyle, Style);
	return CreateRun(TextLayout, RunInfo, InOutModelText, LastCreatedTextBlockStyle, ModelRange);
}
TSharedRef<ISlateRun> FDynamicRichTextDecorator::ImageCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style)
{
	const FTextRange* const BrushNameRange = RunParseResult.MetaData.Find(TEXT("brush"));
	const FTextRange* const TextureNameRange = RunParseResult.MetaData.Find(TEXT("tex"));
	const FTextRange* const MaterialNameRange = RunParseResult.MetaData.Find(TEXT("mat"));

	FTextRange ModelRange;
	ModelRange.BeginIndex = InOutModelText->Len();
	*InOutModelText += TEXT('\x200B'); // Zero-Width Breaking Space
	ModelRange.EndIndex = InOutModelText->Len();

	FRunInfo RunInfo(RunParseResult.Name);
	for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
	{
		RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.EndIndex - Pair.Value.BeginIndex));
	}

	if (BrushNameRange != NULL)
	{
		const FString BrushNameString = OriginalText.Mid(BrushNameRange->BeginIndex, BrushNameRange->EndIndex - BrushNameRange->BeginIndex);

		FName BrushName(*BrushNameString);
		return FSlateImageRun::Create(RunInfo, InOutModelText, Style->GetBrush(BrushName), 0, ModelRange);
	}

	if (TextureNameRange != NULL)
	{
		const FString textureNameString = OriginalText.Mid(TextureNameRange->BeginIndex, TextureNameRange->EndIndex - TextureNameRange->BeginIndex);
		FName ResourceName(*textureNameString);
		//FString ResourcePath = FPaths::EngineContentDir() / TEXT("Slate") / textureNameString; // TODO

		UTexture2D* theTexture = LoadObject<UTexture2D>(NULL, *textureNameString);
		
		const FString* const imageSizeString = RunInfo.MetaData.Find(TEXT("size"));
		TArray<FString> sizeSplitString;
		FVector2D imageSize(SlateBrushDefs::DefaultImageSize, SlateBrushDefs::DefaultImageSize);
		if (imageSizeString && imageSizeString->ParseIntoArray(sizeSplitString, TEXT(";"), true) == 2)
		{
			imageSize.X = FPlatformString::Atof(*sizeSplitString[0]);
			imageSize.Y = FPlatformString::Atof(*sizeSplitString[1]);
		}
		else if (theTexture)
		{
			imageSize.X = theTexture->GetSizeX();
			imageSize.Y = theTexture->GetSizeY();
		}

		TSharedRef<FSlateBrush> imageBrushRef = theTexture ? MakeShareable(new FSlateImageBrush(theTexture, imageSize)) : 
																											MakeShareable(new FSlateImageBrush(textureNameString, imageSize));
		AllSlateBrushes.Add(imageBrushRef);
		return FSlateImageRun::Create(RunInfo, InOutModelText, &imageBrushRef.Get(), 0, ModelRange);
	}

	if (MaterialNameRange != NULL)
	{
		const FString matNameString = OriginalText.Mid(MaterialNameRange->BeginIndex, MaterialNameRange->EndIndex - MaterialNameRange->BeginIndex);

		UMaterial* theMaterial = LoadObject<UMaterial>(NULL, *matNameString);
		if (theMaterial != NULL)
		{
			//UMaterialInstanceDynamic* theMaterial_Dyn = UMaterialInstanceDynamic::Create(theMaterial, nullptr);

			TArray<FString> sizeSplitString;
			FVector2D imageSize(SlateBrushDefs::DefaultImageSize, SlateBrushDefs::DefaultImageSize);
			const FString* const imageSizeString = RunInfo.MetaData.Find(TEXT("size"));
			if (imageSizeString && imageSizeString->ParseIntoArray(sizeSplitString, TEXT(";"), true) == 2)
			{
				imageSize.X = FPlatformString::Atof(*sizeSplitString[0]);
				imageSize.Y = FPlatformString::Atof(*sizeSplitString[1]);
			}

			TSharedRef<FSlateBrush> imageBrushRef = MakeShareable(new FSlateMaterialBrush(*theMaterial, imageSize));
			AllSlateBrushes.Add(imageBrushRef);
			return FSlateImageRun::Create(RunInfo, InOutModelText, &imageBrushRef.Get(), 0, ModelRange);
		}
	}

	// need support predefined FInlineTextImageStyle or not?

	const FInlineTextImageStyle& ImageStyle = FInlineTextImageStyle::GetDefault();
	return FSlateImageRun::Create(RunInfo, InOutModelText, &ImageStyle.Image, ImageStyle.Baseline, ModelRange);
}

TSharedRef<ISlateRun> FDynamicRichTextDecorator::HyperlinkCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style)
{
	FString StyleName = TEXT("Hyperlink");
	FString TextStyleName = TEXT("");

	const FTextRange* const MetaDataStyleNameRange = RunParseResult.MetaData.Find(TEXT("style"));
	if (MetaDataStyleNameRange != NULL)
	{
		const FString MetaDataStyleName = OriginalText.Mid(MetaDataStyleNameRange->BeginIndex, MetaDataStyleNameRange->EndIndex - MetaDataStyleNameRange->BeginIndex);
		StyleName = *MetaDataStyleName;
	}

	const FTextRange* const MetaDataTextStyleNameRange = RunParseResult.MetaData.Find(TEXT("textstyle"));
	if (MetaDataTextStyleNameRange != NULL)
	{
		const FString MetaDataTextStyleName = OriginalText.Mid(MetaDataTextStyleNameRange->BeginIndex, MetaDataTextStyleNameRange->EndIndex - MetaDataTextStyleNameRange->BeginIndex);
		TextStyleName = *MetaDataTextStyleName;
	}

	FTextRange ModelRange;
	ModelRange.BeginIndex = InOutModelText->Len();
	*InOutModelText += OriginalText.Mid(RunParseResult.ContentRange.BeginIndex, RunParseResult.ContentRange.EndIndex - RunParseResult.ContentRange.BeginIndex);
	ModelRange.EndIndex = InOutModelText->Len();

	FRunInfo RunInfo(RunParseResult.Name);
	for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
	{
		RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.EndIndex - Pair.Value.BeginIndex));
	}

	FHyperlinkStyle HyperlinkStyle = Style->GetWidgetStyle<FHyperlinkStyle>(FName(*StyleName));

	if (!TextStyleName.IsEmpty() && Style->HasWidgetStyle<FTextBlockStyle>(FName(*TextStyleName)))
	{
		HyperlinkStyle.SetTextStyle(Style->GetWidgetStyle<FTextBlockStyle>(FName(*TextStyleName)));
	}
	else
	{
		FTextBlockStyle settingStyle;
		CreateTextBlockStyleFromRunInfo(RunInfo, settingStyle);
		HyperlinkStyle.SetTextStyle(settingStyle);
	}

	return FSlateHyperlinkRun::Create(RunInfo, InOutModelText, HyperlinkStyle,
		FSlateHyperlinkRun::FOnClick::CreateSP(this, &FDynamicRichTextDecorator::OnHyperlinkDecoratorClicked),
		FSlateHyperlinkRun::FOnGenerateTooltip(), FSlateHyperlinkRun::FOnGetTooltipText(), ModelRange);
}


TSharedRef<ISlateRun> FDynamicRichTextDecorator::CreateRun(const TSharedRef<FTextLayout>& TextLayout, const FRunInfo& InRunInfo, const TSharedRef< const FString >& InText, const FTextBlockStyle& Style, const FTextRange& InRange)
{
	return MakeShareable(new FDefaultRichTextRun(Decorator.Get(), TextLayout, InRunInfo, InText, Style, InRange));
}

void FDynamicRichTextDecorator::CreateTextBlockStyleFromRunInfo(const FRunInfo& InRunInfo, FTextBlockStyle& OutTextBlockStyle, const ISlateStyle* StyleSet) const
{
	const FString* const StyleSetString = InRunInfo.MetaData.Find(TEXT("textstyle"));
	if (StyleSet && StyleSetString)
	{		
		if (StyleSet->HasWidgetStyle<FTextBlockStyle>(FName(**StyleSetString)))
		{
			OutTextBlockStyle = StyleSet->GetWidgetStyle<FTextBlockStyle>(FName(**StyleSetString));
			return;
		}
		else
			UE_LOG(LogExec, Error, TEXT("unkonwn text style name=%s!"), **StyleSetString);
	}

	FSlateFontInfo currFont;
	FLinearColor currFontColor;

	currFont = DefaultFont;

	const FString* const FontFamilyString = InRunInfo.MetaData.Find(TEXT("font"));
	const FString* const FontSizeString = InRunInfo.MetaData.Find(TEXT("size"));
	const FString* const FontStyleString = InRunInfo.MetaData.Find(TEXT("fontstyle"));
	const FString* const FontColorString = InRunInfo.MetaData.Find(TEXT("color"));
	const FString* const FontOutlineString = InRunInfo.MetaData.Find(TEXT("outline"));
	const FString* const FontShadowString = InRunInfo.MetaData.Find(TEXT("shadow"));
	const FString* const FontUnderlineString = InRunInfo.MetaData.Find(TEXT("underline"));
	const FString* const FontBoldString = InRunInfo.MetaData.Find(TEXT("bold"));
	const FString* const FontItalicString = InRunInfo.MetaData.Find(TEXT("italic"));

	if (FontFamilyString)
	{
		FSoftObjectPath Font(**FontFamilyString);
		if (UObject* FontAsset = Font.TryLoad())
		{
			currFont.FontObject = FontAsset;
		}
	}
#ifdef ENABLE_FONT_BOLD_ITALIC_FUNCTION
	if (FontBoldString)
	{
		currFont.BoldStrength = FontBoldString->IsEmpty() ? 1.0 : static_cast<uint32>(FPlatformString::Atof(**FontBoldString));
	}

	if (FontItalicString)
	{
		currFont.ItalicLean = FontItalicString->IsEmpty() ? 0.5 : FPlatformString::Atof(**FontItalicString);
	}
#endif
	if (FontSizeString)
	{
		currFont.Size = static_cast<uint8>(FPlatformString::Atoi(**FontSizeString));
	}

	if (FontStyleString)
	{
		currFont.TypefaceFontName = FName(**FontStyleString);
	}

	currFontColor = DefaultColor;
	if (FontColorString)
	{
		const FString& FontColorStringRef = *FontColorString;
		ConvertColorString(FontColorStringRef, currFontColor);
	}

	if (FontOutlineString)
	{
		TArray<FString> SplitString;
		if (FontOutlineString->ParseIntoArray(SplitString, TEXT(";"), true) == 2)
		{
			currFont.OutlineSettings.OutlineSize = static_cast<uint8>(FPlatformString::Atoi(*SplitString[0]));
			ConvertColorString(SplitString[1], currFont.OutlineSettings.OutlineColor);
		}
	}

	if (FontShadowString)
	{
		TArray<FString> SplitString;
		if (FontShadowString->ParseIntoArray(SplitString, TEXT(";"), true) == 3)
		{
			FVector2D offset;
			offset.X = FPlatformString::Atof(*SplitString[0]);
			offset.Y = FPlatformString::Atof(*SplitString[1]);
			OutTextBlockStyle.SetShadowOffset(offset);
			FLinearColor shadowColor;
			ConvertColorString(SplitString[2], shadowColor);
			OutTextBlockStyle.SetShadowColorAndOpacity(shadowColor);

		}
	}

	if (FontUnderlineString)
	{
		const FString defaultTexName = FPaths::EngineContentDir() / TEXT("Slate/Old/White.png");
		FSlateImageBrush defaultTextUnderlineBrush(FontUnderlineString->IsEmpty() ? defaultTexName : *FontUnderlineString,
			FVector2D(8.0f, 8.0f), FLinearColor::White, ESlateBrushTileType::Both);
		OutTextBlockStyle.SetUnderlineBrush(defaultTextUnderlineBrush);
	}

	OutTextBlockStyle.SetFont(currFont);
	OutTextBlockStyle.SetColorAndOpacity(currFontColor);
}

bool FDynamicRichTextDecorator::ConvertColorString(const FString& ColorString, FLinearColor& OutParsedColor) const
{
	// Is Hex color?
	if (!ColorString.IsEmpty() && ColorString[0] == TCHAR('#'))
	{
		OutParsedColor = FLinearColor(FColor::FromHex(ColorString));
	}
	else if (OutParsedColor.InitFromString(ColorString))
	{
		// Initialized
	}
	else
	{
		return false;
	}
	return true;
}

void FDynamicRichTextDecorator::OnHyperlinkDecoratorClicked(const FSlateHyperlinkRun::FMetadata& Metadata)
{
	//RichTextHelper::SpawnProClickerPopUp(LOCTEXT("HyperlinkDecoratorExamplePopUpMessage", "You're a <RichText.Tagline.TextHighlight>pro</> at clicking!"), AsShared());
	Decorator->NotifyHyperlinkClicked(Metadata);
}

/////////////////////////////////////////////////////
// UDynamicRichTextBlockDecorator

UDynamicRichTextBlockDecorator::UDynamicRichTextBlockDecorator(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

TSharedRef<ITextDecorator> UDynamicRichTextBlockDecorator::CreateDecorator(const FSlateFontInfo& DefaultFont, const FLinearColor& DefaultColor, URichTextBox* InParentRichTexBox)
{
	ParentRichTextBox = InParentRichTexBox;
	return MakeShareable(new FDynamicRichTextDecorator(this, DefaultFont, DefaultColor));
}

void UDynamicRichTextBlockDecorator::NotifyHyperlinkClicked(const FSlateHyperlinkRun::FMetadata& Metadata)
{
	check(ParentRichTextBox);

	TArray<FString> MetadataStringArray;
	//for (auto Elem = Metadata.CreateConstIterator(); Elem; ++Elem)
	for (auto& Elem : Metadata)
	{
		MetadataStringArray.Push(Elem.Key);
		MetadataStringArray.Push(Elem.Value);
	}

	ParentRichTextBox->HandleOnHyperlinkClicked(MetadataStringArray);
}