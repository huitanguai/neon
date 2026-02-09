// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraUIManagerSubsystem.h"

#include "CommonLocalPlayer.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "GameUIPolicy.h"
#include "PrimaryGameLayout.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UObject/SoftObjectPath.h"
#include "Framework/Application/SlateApplication.h"
//#include "UnLua.h"
#include "DataRegistrySubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "UI/CommonUI/NeonCommonUIData.h"
#include "UI/CommonUI/NeonCommonUserWidgetBase.h"
#include "UI/CommonUI/NeonPrimaryGameLayout.h"
#include "CommonUIExtensions.h"
#include "GameplayTagContainer.h"
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Widgets/Layout/Anchors.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraUIManagerSubsystem)

class FSubsystemCollectionBase;

ULyraUIManagerSubsystem::ULyraUIManagerSubsystem()
{
}

void ULyraUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULyraUIManagerSubsystem::Tick), 0.0f);

	FSlateApplication::Get().OnApplicationMousePreInputButtonDownListenerNoEditor().AddUObject(this, &ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonDown);
	FSlateApplication::Get().OnApplicationMousePreInputtButtonUpListenerNoEditor().AddUObject(this, &ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonUp);
	FSlateApplication::Get().OnApplicationMousePreInputButtonMoveListenerNoEditor().AddUObject(this, &ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonMove);
}

void ULyraUIManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();

	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	ResizedOnDisable();
	CommonUIWidgetsMap.Empty();
	CommonUIWidgetsPool.ResetPool();
}

void ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonDown(const FPointerEvent& PointerEvent)
{
	if (GetWorld() != nullptr)
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.MouseEvent.MouseDown"));
		FPointerEventParam PointerEventParam;
		PointerEventParam.PointerEvent = PointerEvent;
		MessageSubsystem.BroadcastMessage(MyTag, PointerEventParam);
	}
}

void ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonUp(const FPointerEvent& PointerEvent)
{
	if (GetWorld() != nullptr)
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.MouseEvent.MouseUp"));
		FPointerEventParam PointerEventParam;
		PointerEventParam.PointerEvent = PointerEvent;
		MessageSubsystem.BroadcastMessage(MyTag, PointerEventParam);
	}
}

void ULyraUIManagerSubsystem::OnApplicationMousePreInputButtonMove(const FPointerEvent& PointerEvent)
{
	/*if (GetWorld() != nullptr)
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.MouseEvent.MouseMove"));
		FPointerEventParam PointerEventParam;
		PointerEventParam.PointerEvent = PointerEvent;
		MessageSubsystem.BroadcastMessage(MyTag, PointerEventParam));
	}*/
}


ULyraUIManagerSubsystem* ULyraUIManagerSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	if (!World) return nullptr;
	ULyraUIManagerSubsystem* Router = UGameInstance::GetSubsystem<ULyraUIManagerSubsystem>(World->GetGameInstance());
	return Router;
}

bool ULyraUIManagerSubsystem::Tick(float DeltaTime)
{
	SyncRootLayoutVisibilityToShowHUD();
	if (!viewportResizeDelegateHandle.IsValid())
	{
		ResizedOnEnable();
	}
	return true;
}

void ULyraUIManagerSubsystem::SyncRootLayoutVisibilityToShowHUD()
{
	if (const UGameUIPolicy* Policy = GetCurrentUIPolicy())
	{
		for (const ULocalPlayer* LocalPlayer : GetGameInstance()->GetLocalPlayers())
		{
			bool bShouldShowUI = true;
			
			if (const APlayerController* PC = LocalPlayer->GetPlayerController(GetWorld()))
			{
				const AHUD* HUD = PC->GetHUD();

				if (HUD && !HUD->bShowHUD)
				{
					bShouldShowUI = false;
				}
			}

			if (UPrimaryGameLayout* RootLayout = Policy->GetRootLayout(CastChecked<UCommonLocalPlayer>(LocalPlayer)))
			{
				const ESlateVisibility DesiredVisibility = bShouldShowUI ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
				if (DesiredVisibility != RootLayout->GetVisibility())
				{
					RootLayout->SetVisibility(DesiredVisibility);	
				}
			}
		}
	}
}

void ULyraUIManagerSubsystem::ResizedOnEnable()
{
	UWorld* world = GetWorld();
	if (world)
	{
		UGameViewportClient* gameViewport = world->GetGameViewport();
		if (gameViewport)
		{
			if (FViewport* viewport = gameViewport->Viewport)
			{
				ResizedOnDisable();
				viewportResizeDelegateHandle = viewport->ViewportResizedEvent.AddUObject(this, &ULyraUIManagerSubsystem::OnViewportResized);
			}
		}
	}
}

void ULyraUIManagerSubsystem::ResizedOnDisable()
{
	if (viewportResizeDelegateHandle.IsValid())
	{
		if (UWorld* world = GetWorld())
		{
			if (UGameViewportClient* gameViewport = world->GetGameViewport())
			{
				if (FViewport* viewport = gameViewport->Viewport)
				{
					viewport->ViewportResizedEvent.Remove(viewportResizeDelegateHandle);
				}
			}
		}
	}
}

void ULyraUIManagerSubsystem::OnViewportResized(FViewport* viewport, uint32)
{
	
	if (GetWorld() != nullptr)
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.UI.OnViewPortResize"));
		MessageSubsystem.BroadcastMessage(MyTag, FOnViewportResizedParam());
	}
}

void ULyraUIManagerSubsystem::OnExperienceLoaded_Implementation()
{
}

void ULyraUIManagerSubsystem::OnMainHudAddedToList_Implementation()
{


}

bool ULyraUIManagerSubsystem::CreateLayer(const FGameplayTag& LayerID, int32 ZOrder)
{
	UPrimaryGameLayout* RootLayout = GetCurNeonRootLayout();
	if (!IsValid(RootLayout)) return false;
	UNeonPrimaryGameLayout* NeonRootLayout = Cast<UNeonPrimaryGameLayout>(RootLayout);
	if (!IsValid(NeonRootLayout)) return false;
	NeonRootLayout->CreatContainerInLayers(LayerID, ZOrder);
	return true;
}

bool ULyraUIManagerSubsystem::CreateLayerAndPushWidget(const FName& ConfigName)
{
	TObjectPtr<UCommonActivatableWidget>* ActivatableWidget = CommonActivatableWidgetsMap.Find(ConfigName);
	if (ActivatableWidget) return true;

	UPrimaryGameLayout* RootLayout = GetCurNeonRootLayout();
	if (!IsValid(RootLayout)) return false;
	const FNeonCommonUIData* CommonUIData = GetCommonUIData(ConfigName);
	if (!CommonUIData) return false;
	UCommonActivatableWidgetContainerBase* Layer = RootLayout->GetLayerWidget(CommonUIData->LayerID);
	if (!Layer)
	{
		UNeonPrimaryGameLayout* NeonRootLayout = Cast<UNeonPrimaryGameLayout>(RootLayout);
		if (!IsValid(NeonRootLayout)) return false;
		NeonRootLayout->CreatContainerInLayers(CommonUIData->LayerID, CommonUIData->ZOrder);
	}
	TSubclassOf<UCommonActivatableWidget> WidgetSubClass = CommonUIData->WidgeClass.LoadSynchronous();
	if (!WidgetSubClass) return false;
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController) return false;
	if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
	{
		UCommonActivatableWidget* Widget = UCommonUIExtensions::PushContentToLayer_ForPlayer(LocalPlayer, CommonUIData->LayerID, WidgetSubClass);
		CommonActivatableWidgetsMap.Add(ConfigName, Widget);
		return true;
	}
	return false;
}

UCommonActivatableWidget* ULyraUIManagerSubsystem::PushContentToLayer(const FName& ConfigName)
{
	TObjectPtr<UCommonActivatableWidget>* ActivatableWidget = CommonActivatableWidgetsMap.Find(ConfigName);
	if (ActivatableWidget) return *ActivatableWidget;

	const FNeonCommonUIData* CommonUIData = GetCommonUIData(ConfigName);
	if (!CommonUIData) return nullptr;
	TSubclassOf<UCommonActivatableWidget> WidgetSubClass = CommonUIData->WidgeClass.LoadSynchronous();
	if (!WidgetSubClass) return nullptr;
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController) return nullptr;
	if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
	{
		UCommonActivatableWidget* Widget = UCommonUIExtensions::PushContentToLayer_ForPlayer(LocalPlayer, CommonUIData->LayerID, WidgetSubClass);
		CommonActivatableWidgetsMap.Add(ConfigName, Widget);
		return Widget;
	}
	return nullptr;
}

UCommonActivatableWidget* ULyraUIManagerSubsystem::GetActivatableWidgetFormLayer(const FGameplayTag& LayerID)
{
	UPrimaryGameLayout* RootLayout = GetCurNeonRootLayout();
	if (!IsValid(RootLayout)) return nullptr;
	UCommonActivatableWidgetContainerBase* Layer = RootLayout->GetLayerWidget(LayerID);
	if (!IsValid(Layer)) return nullptr;
	return Layer->GetActiveWidget();
}

void ULyraUIManagerSubsystem::PushContentToLayerAsync(const FName& ConfigName)
{
	TObjectPtr<UCommonActivatableWidget>* ActivatableWidget = CommonActivatableWidgetsMap.Find(ConfigName);
	if (ActivatableWidget) return;

	const FDataRegistryId ItemRegistryId(FName("NeonCommonUIData"), ConfigName);
	const FNeonCommonUIData* CommonUIData = GetCommonUIData(ConfigName);
	if (!CommonUIData) return;
	UWorld* World = GetWorld();
	if (!World) return;
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController) return;
	if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
	{
		UCommonUIExtensions::PushStreamedContentToLayer_ForPlayer(LocalPlayer, CommonUIData->LayerID, TSoftClassPtr<UCommonActivatableWidget>(FSoftObjectPath(CommonUIData->WidgeClass.ToString())));
	}
}

void ULyraUIManagerSubsystem::PopContentFromLayer(const FName& ConfigName)
{
	TObjectPtr<UCommonActivatableWidget>* ActivatableWidget = CommonActivatableWidgetsMap.Find(ConfigName);
	if (!ActivatableWidget) return;
	UCommonUIExtensions::PopContentFromLayer(*ActivatableWidget);
	CommonActivatableWidgetsMap.Remove(ConfigName);
}

UUserWidget* ULyraUIManagerSubsystem::ShowWidget(const FName& ConfigName)
{
	TObjectPtr<UUserWidget>* Widget = CommonUIWidgetsMap.Find(ConfigName);
	if (Widget) return *Widget;
	UWorld* World = GetWorld();
	CommonUIWidgetsPool.SetWorld(GetWorld());
	const FNeonCommonUIData* CommonUIData = GetCommonUIData(ConfigName);
	if (!CommonUIData)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraUIManagerSubsystem::ShowWidget  ConfigName [%s] CommonUIData is nullptr!!!!"),*ConfigName.ToString());
		return nullptr;
	}
	TSubclassOf<UUserWidget> WidgetSubClass = CommonUIData->WidgeClass.LoadSynchronous();
	if (!WidgetSubClass)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraUIManagerSubsystem::ShowWidget  [%s] WidgeClass Cant LoadSynchronous!!!!"), *ConfigName.ToString());
		return nullptr;
	}
	UUserWidget* UserWidget = CommonUIWidgetsPool.GetOrCreateInstance(WidgetSubClass);

	if (!UserWidget) return nullptr;

	bool result = AddViewToContain(UserWidget, CommonUIData);
	if (!result)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraUIManagerSubsystem::ShowWidget AddViewToContain Faild!!!!"), *CommonUIData->LayerID.ToString());
		return nullptr;
	}
	CommonUIWidgetsMap.Add(ConfigName, UserWidget);
	UNeonCommonUserWidgetBase* CommonUserWidget = Cast<UNeonCommonUserWidgetBase>(UserWidget);
	if (IsValid(CommonUserWidget))
	{
		CommonUserWidget->OnShow();
	}
	return UserWidget;
}

void ULyraUIManagerSubsystem::ShowWidgetAsync(const FName& ConfigName)
{
	TObjectPtr<UUserWidget>* Widget = CommonUIWidgetsMap.Find(ConfigName);
	if (Widget) return;
	UWorld* World = GetWorld();
	CommonUIWidgetsPool.SetWorld(GetWorld());
	const FDataRegistryId ItemRegistryId(FName("NeonCommonUIData"), ConfigName);
	const FNeonCommonUIData* CommonUIData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonCommonUIData>(ItemRegistryId);
	if (!CommonUIData)
	{
		TWeakObjectPtr<ULyraUIManagerSubsystem> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, ConfigName](const FDataRegistryAcquireResult& ItemHandle) {
		if (!WeakThis.IsValid())
		{
			return;
		}
		if (const FNeonCommonUIData* ItemData = ItemHandle.GetItem<FNeonCommonUIData>())
		{
			WeakThis->HandleNeonCommonUIDataLoaded(ConfigName, ItemData);
		}
		}));
	}
	else
	{
		HandleNeonCommonUIDataLoaded(ConfigName, CommonUIData);
	}

}

void ULyraUIManagerSubsystem::HandleNeonCommonUIDataLoaded(const FName& ConfigName, const FNeonCommonUIData* CommonUIData)
{
	TWeakObjectPtr<ULyraUIManagerSubsystem> WeakThis = MakeWeakObjectPtr(this);
	CommonUIData->WidgeClass.LoadAsync(FLoadSoftObjectPathAsyncDelegate::CreateLambda([WeakThis, ConfigName, CommonUIData](const FSoftObjectPath& InSoftObjectPath, UObject* InObject)
	{

		TSubclassOf<UUserWidget> WidgetSubClass = Cast<UClass>(InObject);
		if (!WidgetSubClass) return;
		UUserWidget* UserWidget = WeakThis->CommonUIWidgetsPool.GetOrCreateInstance(WidgetSubClass);

		if (!UserWidget) return;

		WeakThis->AddViewToContain(UserWidget, CommonUIData);
		WeakThis->CommonUIWidgetsMap.Add(ConfigName, UserWidget);
		UNeonCommonUserWidgetBase* CommonUserWidget = Cast<UNeonCommonUserWidgetBase>(UserWidget);
		if (IsValid(CommonUserWidget))
		{
			CommonUserWidget->OnShow();
		}
		return;
	}));
}

UUserWidget* ULyraUIManagerSubsystem::GetWidget(const FName& ConfigName)
{
	TObjectPtr<UUserWidget>* Widget = CommonUIWidgetsMap.Find(ConfigName);
	if (!Widget) return nullptr;
	return *Widget;
}

UCommonActivatableWidget* ULyraUIManagerSubsystem::GetActivatableWidget(const FName& ConfigName)
{
	TObjectPtr<UCommonActivatableWidget>* Widget = CommonActivatableWidgetsMap.Find(ConfigName);
	if (!Widget) return nullptr;
	return *Widget;
}

void ULyraUIManagerSubsystem::HideWidget(const FName& ConfigName, bool bRemoveToPool)
{
	TObjectPtr<UUserWidget>* Widget = CommonUIWidgetsMap.Find(ConfigName);
	if (!Widget) return;
	UNeonCommonUserWidgetBase* CommonUserWidget = Cast<UNeonCommonUserWidgetBase>(*Widget);
	if (IsValid(CommonUserWidget))
	{
		CommonUserWidget->OnHide();
	}
	(*Widget)->RemoveFromParent();
	CommonUIWidgetsPool.Release(*Widget, bRemoveToPool);
	CommonUIWidgetsMap.Remove(ConfigName);
}

bool ULyraUIManagerSubsystem::AddViewToContain(UUserWidget* UserWidget, const FNeonCommonUIData* CommonUIData)
{
	UPrimaryGameLayout* RootLayout = GetCurNeonRootLayout();
	if (!IsValid(RootLayout)) return false;
	UCommonActivatableWidgetContainerBase* Layer = RootLayout->GetLayerWidget(CommonUIData->LayerID);
	if (!IsValid(Layer)) return false;
	UCommonActivatableWidget* ActivatableWidget = Layer->GetActiveWidget();
	if (!IsValid(ActivatableWidget))
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraUIManagerSubsystem::AddViewToContain Cant Find Layer [%s] CommonActivatableWidget!!!!"), *CommonUIData->LayerID.ToString());
		return false;
	}
	UPanelWidget* Panelwidget = FindHighestPanelWidget(ActivatableWidget);
	if (!IsValid(Panelwidget)) return false;
	Panelwidget->AddChild(UserWidget);
	UCanvasPanelSlot* SlotCanvas = UWidgetLayoutLibrary::SlotAsCanvasSlot(UserWidget);

	if (IsValid(SlotCanvas))
	{
		FAnchors Anchors{0.f, 0.f, 1.f, 1.f};
		SlotCanvas->SetAnchors(Anchors);

		FMargin Margin{0.f};
		SlotCanvas->SetOffsets(Margin);

		SlotCanvas->SetZOrder(CommonUIData->ZOrder);
	}
	return true;
}

UPanelWidget* ULyraUIManagerSubsystem::FindHighestPanelWidget(UCommonActivatableWidget* ActivatableWidget)
{
	UWidget *CurRoot= ActivatableWidget->GetRootWidget();
	do
	{
		UPanelWidget* PanelWidget = Cast<UPanelWidget>(CurRoot);
		if (!IsValid(PanelWidget)) return nullptr;
		if (PanelWidget->CanHaveMultipleChildren() && PanelWidget->IsA<UCanvasPanel>())
		{
			return PanelWidget;
		}
		else
		{
			CurRoot = PanelWidget->GetChildAt(0);
			if (!IsValid(CurRoot)) return nullptr;
		}
	} while (true);

	
}

void ULyraUIManagerSubsystem::RemoveContentFromLayer(UCommonActivatableWidget* ActivatableWidget)
{
	for (auto &i: CommonActivatableWidgetsMap)
	{
		if (ActivatableWidget == i.Value)
		{		
			CommonActivatableWidgetsMap.Remove(i.Key);
			break;
		}
	}
	UCommonUIExtensions::PopContentFromLayer(ActivatableWidget);
}

void ULyraUIManagerSubsystem::OnGameOver()
{
	for (auto i : CommonUIWidgetsMap)
	{
		if (!IsValid(i.Value)) continue;
		i.Value->RemoveFromParent();
		CommonUIWidgetsPool.Release(i.Value, true);
	}
	CommonUIWidgetsMap.Empty();

	for (auto i : CommonActivatableWidgetsMap)
	{
		if (!IsValid(i.Value)) continue;
		UCommonUIExtensions::PopContentFromLayer(i.Value);
	}
	CommonActivatableWidgetsMap.Empty();
}

UPrimaryGameLayout* ULyraUIManagerSubsystem::GetCurNeonRootLayout()
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController) return nullptr;
	UGameUIPolicy* UIPolicy = GetCurrentUIPolicy();
	if (!UIPolicy) return nullptr;
	UPrimaryGameLayout* RootLayout = UIPolicy->GetRootLayout(CastChecked<UCommonLocalPlayer>(PlayerController->GetLocalPlayer()));
	return RootLayout;
}

const FNeonCommonUIData* ULyraUIManagerSubsystem::GetCommonUIData(const FName& ConfigName)
{
	const static FName CommonUIDataName("NeonCommonUIData");
	const FDataRegistryId ItemRegistryId(CommonUIDataName, ConfigName);
	if (const FNeonCommonUIData* CommonUIData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonCommonUIData>(ItemRegistryId))
	{
		return CommonUIData;
	}

	//NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("NeonCommonUIData not found with ID: %s"), *(ConfigName.ToString()));
	return nullptr;
}

