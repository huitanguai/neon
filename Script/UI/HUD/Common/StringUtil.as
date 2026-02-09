namespace StringUtil
{
    //@param Number 要格式化的数字
    //@param Precision 要保留的小数
    UFUNCTION()
    FString ConvertNumToStringFormat(double Number, int Precision = 1)
    {
        TArray<FString> Suffixes;
        Suffixes.Add("");
        Suffixes.Add("K");
        Suffixes.Add("M");
        Suffixes.Add("G");
        Suffixes.Add("T");
        Suffixes.Add("P");
        Suffixes.Add("E");


        int32 SuffixIndex = 0;

        // 处理负数
        const FString Sign = Number < 0 ? "-" : "";
        double AbsNumber = Math::Abs(Number);

        // 确定合适的单位
        while (AbsNumber >= 1000.0 && SuffixIndex < Suffixes.Num() - 1)
        {
            AbsNumber /= 1000.0;
            SuffixIndex++;
        }

        FString PrecisionStr = GetPrecisionFormatStr(AbsNumber, Precision);
        return FString::Format("{0}{1}{2}",Sign, PrecisionStr, Suffixes[SuffixIndex]);
    }

    //数字保留小数位数
    UFUNCTION()
    FString GetPrecisionFormatStr(double Number, int Precision = 1)
    {
        FString FormatStr = f"{Number :.0f}";
        switch(Precision)
        {
            case 0:
                FormatStr = f"{Number :.0f}";
                break;
            case 1:
                FormatStr = f"{Number :.1f}";
                break;
            case 2:
                FormatStr = f"{Number :.2f}";
                break;
            case 3:
                FormatStr = f"{Number :.3f}";
                break;
            case 4:
                FormatStr = f"{Number :.4f}";
                break;
            default:
                break;
        }

        return FormatStr;
    }

    UFUNCTION()
    FText GetItemTypeName(EItemType ItemType)
    {
        FText ItemTypeName = FText();
        switch(ItemType)
        {
            case EItemType::Weapon:
            ItemTypeName = NeonL10N::GetCodeText("Weapon");
            break;
            case EItemType::CureHp:
            ItemTypeName = NeonL10N::GetCodeText("Medicine");
            break;
            case EItemType::Currency:
            ItemTypeName = NeonL10N::GetCodeText("Currency");
            break;
            case EItemType::Supply:
            ItemTypeName = NeonL10N::GetCodeText("Supply");
            break;
            case EItemType::Skin:
            ItemTypeName = NeonL10N::GetCodeText("Skin");
            break;
            case EItemType::Character:
            ItemTypeName = NeonL10N::GetCodeText("Character");
            break;
            default:
            break;
        }

        return ItemTypeName;
    }

    /**逗号分隔 */
    FText FormatInt(int Number)
    {
        return FText::AsNumber(Number,FNumberFormattingOptions());
    }
}