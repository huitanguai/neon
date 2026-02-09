 enum EItemFromtype
 {
   //其他
   TYPE_OTHER,
   //个人背包
   TYPE_BAG,
  //宝箱 容器
   TYPE_PICK,
   //身上穿戴的装备栏
   TYPE_WEAR,
   //共享背包
   TYPE_SHAREDBAG,
   //生产模块
   TYPE_CRAFT_LOBBY,
 }

 struct FBagItemSelect
 {
   int32 SelectIndex;
   EItemFromtype FromType;
   int64 OwnerPlayerUID;//拥有者
 }

 struct FBagItemDargData
 {
   UBackpackItemEntry ItemEntry;
   EItemFromtype FromType;
   int32 Index;
   FVector2D Position;
   FPointerEvent MouseInfo;
   UBagItem DropItem;
   bool bNeedBack = false;
   int32 InWidgetIndex;
 }
 
  enum ECollectiveValueType //集体价值档位
  {
    StageNone   UMETA(DisplayName = "低保"),
    StageOne    UMETA(DisplayName = "集体价值一档"),
    StageTwo    UMETA(DisplayName = "集体价值一二档"),
    StageThree  UMETA(DisplayName = "集体价值三档"),
  }

  
 struct FBagSettlementTaxRate
 {
    //档位
    UPROPERTY()
    ECollectiveValueType CollectiveValueType;
    //基础税率
    UPROPERTY()
    float TaxRate;
    //基础税率减免
    float BaseReduce;
    //贡献王税率减免
    float ContributionKingReduce;
    //MVP税率减免
    float MVPTaxRateReduce;
    //团队评价减免
 }

namespace BagDef
{
   //品质色
   const FString WARE_COLOR_WHITE = "#949b9f";
   const FString WARE_COLOR_GREEN = "#69976f";
   const FString WARE_COLOR_BLUE = "#708dbd";
   const FString WARE_COLOR_RED = "#fd5f5fff";
   const FString WARE_COLOR_PURPLE = "#846092";
   const FString WARE_COLOR_GOLDEN = "#cda50d";
}