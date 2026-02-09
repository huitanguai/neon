// 物品品质对应的一些数据没有走配表，改成用接口hardcode实现。
namespace ItemQaulityUtils
{
    FName GetIconResIDByItemQuality(EItemQuality eQuality)
    {
        switch(eQuality)
        {
            case EItemQuality::White: return n"item_box_White";
            case EItemQuality::Green: return n"item_box_green";
            case EItemQuality::Blue: return n"item_box_Blue";
            case EItemQuality::Purple: return n"item_box_Purple";
            case EItemQuality::Gold: return n"item_box_Gold";
            case EItemQuality::Red: return n"item_box_red";
            default:
                Error(f"ItemQaulityUtils::GetIconResIDByItemQuality(), invalid quality type:{eQuality}");
                return NAME_None;
        }
    }

    FLinearColor GetColorByQuality(EItemQuality eQuality)
    {
        switch(eQuality)
        {
            case EItemQuality::White: return DTConfigUtil::GetLinearColorByName(n"Quality_White");
            case EItemQuality::Green: return DTConfigUtil::GetLinearColorByName(n"Quality_Green");
            case EItemQuality::Blue: return DTConfigUtil::GetLinearColorByName(n"Quality_Blue");
            case EItemQuality::Purple: return DTConfigUtil::GetLinearColorByName(n"Quality_Purple");
            case EItemQuality::Gold: return DTConfigUtil::GetLinearColorByName(n"Quality_Gold");
            case EItemQuality::Red: return DTConfigUtil::GetLinearColorByName(n"Quality_Red");
            default:
                Error(f"ItemQaulityUtils::GetColorByQuality(), invalid quality type:{eQuality}");
                return FLinearColor::White;
        }
    }

    FText GetNameByItemQuality(EItemQuality eQuality)
    {
         switch(eQuality)
        {
            case EItemQuality::White: return NeonL10N::GetCodeText("Quality_White");
            case EItemQuality::Green: return NeonL10N::GetCodeText("Quality_Green");
            case EItemQuality::Blue: return NeonL10N::GetCodeText("Quality_Blue");
            case EItemQuality::Purple: return NeonL10N::GetCodeText("Quality_Purple");
            case EItemQuality::Gold: return NeonL10N::GetCodeText("Quality_Gold");
            case EItemQuality::Red: return NeonL10N::GetCodeText("Quality_Red");
            default:
                Error(f"ItemQaulityUtils::GetColorByQuality(), invalid quality type:{eQuality}");
                return FText();
        }
    }
}