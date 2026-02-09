#include "NeonAIDebugSubsystem.h"

#include "imgui.h"
#include "NeonAIDebugSettings.h"
#include "NeonAIDebugTypes.h"
#include "AI/NeonAISettings.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "BoneControllers/AnimNode_AnimDynamics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/ActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameModes/LyraGameMode.h"
#include "Player/LyraPlayerController.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"

namespace  UE::NeonAI::Debug
{
	bool bEnableSelectActor = false;
	
	FAutoConsoleVariableRef CVarNeonAIDebugEnableSelectActor(
		TEXT("neon.ai.debug.EnableSelectActor"),
		bEnableSelectActor,
		TEXT("Enable select actor."),
		ECVF_Default);

	bool bEnableImGuiDebug = false;
	FAutoConsoleVariableRef CVarNeonAIDebugEnableImGuiDebug(
		TEXT("neon.ai.debug.EnableImGuiDebug"),
		bEnableImGuiDebug,
		TEXT("Enable ImGui debug."),
		ECVF_Default);
	
}


void UNeonAIDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (const UNeonAIDebugSettings* AISettings = UNeonAIDebugSettings::Get())
	{
		ActorClassDebuggerArray = AISettings->ActorClassDebuggerMap;
	}
	LoadLayoutConfig();
}

void UNeonAIDebugSubsystem::Deinitialize()
{
	Super::Deinitialize();

	for (auto& Debugger : DebuggerMap)
	{
		if (IsValid(Debugger.Value))
		{
			Debugger.Value->Deinitialize();
		}
	}

	SaveLayoutConfig();

	bool bEnableCollectDSDataInfo = true;
	
#if UE_BUILD_SHIPPING
	bEnableCollectDSDataInfo = UNeonAIDebugSettings::Get() ? UNeonAIDebugSettings::Get()->bEnableShippingCollectDSDataInfo : false;
#endif
	
	if (GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		if (bEnableCollectDSDataInfo)
		{
			FGameModeEvents::GameModePostLoginEvent.RemoveAll(this);
			FGameModeEvents::GameModeLogoutEvent.RemoveAll(this);
		}
	}
}

void UNeonAIDebugSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const ENetMode NetMode = GetWorld()->GetNetMode();

	if (!UE::NeonAI::Debug::bEnableImGuiDebug)
	{
		return;
	}

	if (NetMode == NM_Client || NetMode == NM_Standalone)
	{
		if (UE::NeonAI::Debug::bEnableSelectActor)
		{
			BeginSelectActor();
		}
		else
		{
			EndSelectActor();
		}
			
		TickSelectActor();
		
		const ImGui::FScopedContext ScopedContext;
		
		if (ScopedContext)
		{
			DrawDebugImGui();
		}
		
		for (auto& Debugger : DebuggerMap)
		{
			if (IsValid(Debugger.Value))
			{
				Debugger.Value->Tick(GetWorld(), DeltaTime);
			}
		}
	}
}

TStatId UNeonAIDebugSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAIDebugSubsystem, STATGROUP_Tickables);
}

void UNeonAIDebugSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	bool bEnableCollectDSDataInfo = true;
#if UE_BUILD_SHIPPING
	bEnableCollectDSDataInfo = UNeonAIDebugSettings::Get() ? UNeonAIDebugSettings::Get()->bEnableShippingCollectDSDataInfo : false;
#endif
	
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		if (bEnableCollectDSDataInfo)
		{
			FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &UNeonAIDebugSubsystem::HandlePlayerLogin);
			FGameModeEvents::GameModeLogoutEvent.AddUObject(this, &UNeonAIDebugSubsystem::HandlePlayerLogout);
		}
	}
}

bool UNeonAIDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer);
	
	// if (!Super::ShouldCreateSubsystem(Outer))
	// {
	// 	return false;
	// }
	//
	// UWorld* World = Cast<UWorld>(Outer);
	// check(World);
	// return World->GetNetMode()()== NM_Client || World->GetNetMode() == NM_Standalone; 
}

void UNeonAIDebugSubsystem::DrawDebugImGui()
{
	const ImGuiViewport* main_viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(ImVec2(main_viewport->WorkPos.x + 650, main_viewport->WorkPos.y + 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(550, 680), ImGuiCond_FirstUseEver);

	// Demonstrate the various window flags. Typically you would just use the default!
	static bool bDrawDebugImGui = false;
	static bool no_titlebar = false;
	static bool no_scrollbar = false;
	static bool no_menu = false;
	static bool no_move = false;
	static bool no_resize = false;
	static bool no_collapse = false;
	static bool no_close = false;
	static bool no_nav = false;
	static bool no_background = false;
	static bool no_bring_to_front = false;
	static bool no_docking = false;
	static bool unsaved_document = false;

	bool* p_open = &bDrawDebugImGui;

	ImGuiWindowFlags window_flags = 0;
	if (no_titlebar)        window_flags |= ImGuiWindowFlags_NoTitleBar;
	if (no_scrollbar)       window_flags |= ImGuiWindowFlags_NoScrollbar;
	if (!no_menu)           window_flags |= ImGuiWindowFlags_MenuBar;
	if (no_move)            window_flags |= ImGuiWindowFlags_NoMove;
	if (no_resize)          window_flags |= ImGuiWindowFlags_NoResize;
	if (no_collapse)        window_flags |= ImGuiWindowFlags_NoCollapse;
	if (no_nav)             window_flags |= ImGuiWindowFlags_NoNav;
	if (no_background)      window_flags |= ImGuiWindowFlags_NoBackground;
	if (no_bring_to_front)  window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus;
	if (no_docking)         window_flags |= ImGuiWindowFlags_NoDocking;
	if (unsaved_document)   window_flags |= ImGuiWindowFlags_UnsavedDocument;
	if (no_close)           p_open = NULL;
	
	if (!ImGui::Begin("Neon AI Debug", p_open, window_flags))
	{
		ImGui::End();
		return;
	}
	if (ImGui::CollapsingHeader("Debug UI"))
	{
		ImGuiIO& IO = ImGui::GetIO();
		ImGui::Text("WantCaptureKeyboard: %s", IO.WantCaptureKeyboard ? "True" : "False");
		ImGui::SameLine();
		ImGui::Text("WantCaptureMouse : %s", IO.WantCaptureMouse ? "True" : "False");
		ImGui::Separator();
	}
	

	// Most "big" widgets share a common width settings by default. See 'Demo->Layout->Widgets Width' for details.
	ImGui::PushItemWidth(ImGui::GetFontSize() * -12);           // e.g. Leave a fixed amount of width for labels (by passing a negative value), the rest goes to widgets.
	//ImGui::PushItemWidth(-ImGui::GetWindowWidth() * 0.35f);   // e.g. Use 2/3 of the space for widgets and 1/3 for labels (right align)

		
	//ImGui::Text("Neon AI Debug ImGui");
	ImGui::Spacing();
	
	if (ImGui::CollapsingHeader("Misc"))
	{
		DrawMainImGui();
	}
	ImGui::Separator();
	if (ImGui::CollapsingHeader("Actors"))
	{
		DrawActorsPanel();
	}

	

	ImGui::End();
}

void UNeonAIDebugSubsystem::DrawMainImGui()
{
	if (ImGui::TreeNode("Global Info"))
	{
		UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
		if (IsValid(AIManager))
		{
			AIManager->DrawImGui();
		}
		ImGui::TreePop();
		ImGui::Spacing();
	}

	if (ImGui::TreeNode("Debug Actor Config"))
	{
		ImGui::SeparatorText("Selection");
		ImGui::Checkbox("Enable Select Actor", &UE::NeonAI::Debug::bEnableSelectActor);

		ImGui::SeparatorText("Actor Class");
		if (ImGui::BeginTable("ConfigTable", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings))
		{
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted("Class Name");
			ImGui::TableSetColumnIndex(1); ImGui::SetNextItemWidth(-1); ImGui::InputText("##DebugClassName", DebugActorClassName, IM_ARRAYSIZE(DebugActorClassName));
			ImGui::SameLine(); HelpMarker(TEXT("The class name of the actor to debug, ex. NeonAICharacter"));

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted("Actions");
			ImGui::TableSetColumnIndex(1);
			if (ImGui::Button("Refresh Actors")) { RefreshActorList(); }
			ImGui::SameLine(); if (ImGui::Button("Save Layout")) { SaveLayoutConfig(); }
			ImGui::EndTable();
		}

		ImGui::TreePop();
		ImGui::Spacing();
	}
}

void UNeonAIDebugSubsystem::DrawSelectedActor()
{
	if (ImGui::TreeNode("Selected Actor"))
	{
		if (CachedSelectedActor.IsValid())
		{
			DrawDebugActorData(CachedSelectedActor.Get());
		}
		ImGui::TreePop();
		ImGui::Spacing();
	}
}

void UNeonAIDebugSubsystem::DrawAllActorsOfClass()
{
	if (ImGui::TreeNode("Debug Actors Of Class"))
	{
		if (UClass* DebugActorClass = GetDebugActorClass(DebugActorClassName))
		{
			TArray<AActor*> DebugActors;
			GetAllActorsOfClass(DebugActorClass, DebugActors);
			for (AActor* DebugActor : DebugActors)
			{
				DrawDebugActorData(DebugActor);
			}
		}
		ImGui::TreePop();
		ImGui::Spacing();
	}
}

void UNeonAIDebugSubsystem::DrawActorsPanel()
{
	// Top toolbar
	ImGui::Checkbox("Show All Details", &bShowAllActorsDetails);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(200.0f);
	ImGui::InputText("Filter", ActorSearchFilter, IM_ARRAYSIZE(ActorSearchFilter));
	ImGui::SameLine();
	if (ImGui::Button("Reload"))
	{
		RefreshActorList();
	}
	ImGui::SameLine();
	ImGui::Checkbox("Enable SelectActor", &UE::NeonAI::Debug::bEnableSelectActor);
	ImGui::SameLine();
	ImGui::TextDisabled("Hit:");
	ImGui::SameLine();
	if (ViewHitActor.IsValid()) { ImGui::Text("%s", TCHAR_TO_ANSI(*ViewHitActor->GetName())); }
	else { ImGui::TextDisabled("None"); }
	ImGui::SameLine();
	if (ImGui::Button("Set As Selection")) { SelectFromViewHit(); }
	ImGui::SameLine();
	if (ImGui::Button("Clear Selection")) { CachedSelectedActor.Reset(); SelectedActorIndex = INDEX_NONE; }

	// DebugActor (DS) controls row
	ImGui::Separator();
	ImGui::TextDisabled("DebugActor (DS):");
	ImGui::SameLine();
	if (CachedDebugActor.IsValid()) { ImGui::Text("%s", TCHAR_TO_ANSI(*CachedDebugActor->GetName())); }
	else { ImGui::TextDisabled("None"); }
	ImGui::SameLine();
	bool bCanSetDebug = CachedSelectedActor.IsValid();
	if (!bCanSetDebug) ImGui::BeginDisabled();
	if (ImGui::Button("Set Selected As DebugActor")) { SetDebugActor(CachedSelectedActor.Get()); }
	if (!bCanSetDebug) ImGui::EndDisabled();
	ImGui::SameLine();
	if (ImGui::Button("Clear DebugActor")) { SetDebugActor(nullptr); }
	ImGui::SameLine();
	ImGui::TextDisabled("Last DS From:");
	ImGui::SameLine();
	if (!CachedDsDebugActorName.IsEmpty()) { ImGui::Text("%s", TCHAR_TO_ANSI(*CachedDsDebugActorName)); }
	else { ImGui::TextDisabled("N/A"); }

	// Two-pane layout
	const float availableWidth = ImGui::GetContentRegionAvail().x;
	const float availableHeight = ImGui::GetContentRegionAvail().y;
	const float splitterWidth = 6.0f;
	LeftPaneWidth = FMath::Clamp(LeftPaneWidth, 180.0f, availableWidth - 180.0f);

	ImGui::BeginChild("LeftPane", ImVec2(LeftPaneWidth, availableHeight), true);
	{
		// Ensure list is ready
		if (CachedActorsOfClass.Num() == 0)
		{
			RefreshActorList();
		}

		int32 visibleIndex = 0;
		if (ImGui::BeginTable("ActorsTable", 3, ImGuiTableFlags_Resizable | ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("Dist", ImGuiTableColumnFlags_WidthFixed, 60.0f);
			ImGui::TableSetupColumn("Role", ImGuiTableColumnFlags_WidthFixed, 90.0f);
			ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
			// Name header
			ImGui::TableSetColumnIndex(0);
			{
				const char* base = "Name";
				bool active = (CurrentSortKey == EActorSortKey::Name);
				ImGui::PushID(0);
				if (ImGui::Selectable(base, active, ImGuiSelectableFlags_SpanAllColumns))
				{
					bSortAscending = active ? !bSortAscending : true;
					CurrentSortKey = EActorSortKey::Name;
					SortActorList();
				}
				if (active)
				{
					ImGui::SameLine(); ImGui::TextUnformatted(bSortAscending ? "\u25B2" : "\u25BC");
				}
				ImGui::PopID();
			}
			// Dist header
			ImGui::TableSetColumnIndex(1);
			{
				const char* base = "Dist";
				bool active = (CurrentSortKey == EActorSortKey::Distance);
				ImGui::PushID(1);
				if (ImGui::Selectable(base, active, ImGuiSelectableFlags_SpanAllColumns))
				{
					bSortAscending = active ? !bSortAscending : true;
					CurrentSortKey = EActorSortKey::Distance;
					SortActorList();
				}
				if (active)
				{
					ImGui::SameLine(); ImGui::TextUnformatted(bSortAscending ? "\u25B2" : "\u25BC");
				}
				ImGui::PopID();
			}
			// Role header
			ImGui::TableSetColumnIndex(2);
			{
				const char* base = "Role";
				bool active = (CurrentSortKey == EActorSortKey::LocalRole);
				ImGui::PushID(2);
				if (ImGui::Selectable(base, active, ImGuiSelectableFlags_SpanAllColumns))
				{
					bSortAscending = active ? !bSortAscending : true;
					CurrentSortKey = EActorSortKey::LocalRole;
					SortActorList();
				}
				if (active)
				{
					ImGui::SameLine(); ImGui::TextUnformatted(bSortAscending ? "\u25B2" : "\u25BC");
				}
				ImGui::PopID();
			}
 
			for (int32 i = 0; i < CachedActorsOfClass.Num(); ++i)
			{
				TWeakObjectPtr<AActor> Actor = CachedActorsOfClass[i];
				if (!Actor.IsValid()) continue;
				const FString& Name = Actor->GetName();
				if (ActorSearchFilter[0] != '\0')
				{
					FString Filter(ActorSearchFilter);
					if (!Name.Contains(Filter))
					{
						continue;
					}
				}

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				DrawActorListItem(i, Actor);

				ImGui::TableSetColumnIndex(1);
				float Dist = UNeonActorDebugImGui::GetDistanceToLocalPlayerCamera(Actor);
				if (Dist >= 0.0f) { ImGui::Text("%.0f", Dist); } else { ImGui::TextDisabled("-"); }

				ImGui::TableSetColumnIndex(2);
				ENetRole LocalRole = Actor->GetLocalRole();
				ImGui::Text("%s", TCHAR_TO_ANSI(*UEnum::GetValueAsString(LocalRole)));

				visibleIndex++;
			}

			ImGui::EndTable();
		}
	}
	ImGui::EndChild();

	ImGui::SameLine();

	// Splitter
	ImGui::InvisibleButton("splitter", ImVec2(splitterWidth, availableHeight));
	if (ImGui::IsItemActive())
	{
		LeftPaneWidth += ImGui::GetIO().MouseDelta.x;
	}

	ImGui::SameLine();

	ImGui::BeginChild("RightPane", ImVec2(0, availableHeight), true);
	{
		if (bShowAllActorsDetails)
		{
			// If a selection exists, prefer showing only the selected actor to avoid clutter
			if (CachedSelectedActor.IsValid())
			{
				ImGui::PushID(CachedSelectedActor.Get());
				DrawActorRightTabs(CachedSelectedActor.Get());
				ImGui::PopID();
			}
			else
			{
				for (int32 i = 0; i < CachedActorsOfClass.Num(); ++i)
				{
					if (CachedActorsOfClass[i].IsValid() && PassesFilter(CachedActorsOfClass[i]))
					{
						ImGui::PushID(CachedActorsOfClass[i].Get());
						DrawActorRightTabs(CachedActorsOfClass[i].Get());
						ImGui::PopID();
					}
				}
			}
		}
		else
		{
			if (CachedSelectedActor.IsValid())
			{
				ImGui::PushID(CachedSelectedActor.Get());
				DrawActorRightTabs(CachedSelectedActor.Get());
				ImGui::PopID();
			}
			else
			{
				ImGui::TextDisabled("No actor selected.");
			}
		}
	}
	ImGui::EndChild();
}

void UNeonAIDebugSubsystem::RefreshActorList()
{
	CachedActorsOfClass.Reset();
	SelectedActorIndex = INDEX_NONE;

	if (UClass* DebugActorClass = GetDebugActorClass(DebugActorClassName))
	{
		TArray<AActor*> Found;
		GetAllActorsOfClass(DebugActorClass, Found);
		CachedActorsOfClass.Reserve(Found.Num());
		for (AActor* Actor : Found)
		{
			CachedActorsOfClass.Add(Actor);
		}
	}

	// Try keep selection if still valid
	if (CachedSelectedActor.IsValid())
	{
		for (int32 i = 0; i < CachedActorsOfClass.Num(); ++i)
		{
			if (CachedActorsOfClass[i].Get() == CachedSelectedActor.Get())
			{
				SelectedActorIndex = i;
				break;
			}
		}
	}
}

void UNeonAIDebugSubsystem::DrawActorListItem(int32 Index, TWeakObjectPtr<AActor> Actor)
{
	if (!Actor.IsValid()) return;

	const bool bIsSelected = (CachedSelectedActor.IsValid() && CachedSelectedActor.Get() == Actor.Get());
	FString Label = FString::Printf(TEXT("%s##%d"), *Actor->GetName(), Index);
	ImGui::PushID(Actor.Get());
	bool clicked = ImGui::Selectable(TCHAR_TO_ANSI(*Label), bIsSelected, ImGuiSelectableFlags_SpanAllColumns);
	if (clicked)
	{
		if (bIsSelected)
		{
			// toggle off
			SelectedActorIndex = INDEX_NONE;
			SetSelectedActor(nullptr);
			//CachedSelectedActor.Reset();
		}
		else
		{
			SelectedActorIndex = Index;
			//CachedSelectedActor = Actor;
			SetSelectedActor(Actor.Get());
		}
	}
	ImGui::PopID();
}

void UNeonAIDebugSubsystem::HelpMarker(const FString& Desc)
{
	ImGui::TextDisabled("(?)");
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(TCHAR_TO_ANSI(*Desc));
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

UClass* UNeonAIDebugSubsystem::GetDebugActorClass(const FString& ClassName)
{
	FString FullClassPath = ClassName.Contains("/Script/") ? ClassName : "/Script/NeonGame." + ClassName;
	return LoadClass<AActor>(nullptr, *FullClassPath);
}

void UNeonAIDebugSubsystem::CollectDSActorDataInfo(AActor* InActor, FString& OutData)
{
	if (UNeonDebugImGuiBase* Debugger = FindOrCreateDebugger(InActor->GetClass()))
	{
		if (UNeonActorDebugImGui* ActorDebugger = Cast<UNeonActorDebugImGui>(Debugger))
		{
			ActorDebugger->GetDSActorData(InActor, OutData);
		}
	}
}

void UNeonAIDebugSubsystem::SetClientGameplayDebuggerReplicator(ANeonAIGameplayDebuggerReplicator* Replicator)
{
	ClientGameplayDebuggerReplicator = Replicator;
}

void UNeonAIDebugSubsystem::OnReceiveDSActorInfo(const FString& ActorName, const FString& DataInfo, int32 SectionIndex,
	int32 TotalSections)
{
	if (CachedDsDebugActorName != ActorName)
	{
		ReceivedRawBuffer.Empty(TotalSections);
		ReceivedRawBuffer.SetNum(TotalSections);
	}

	CachedDsDebugActorName = ActorName;
	ReceivedRawBuffer[SectionIndex] = DataInfo;

	bool bParseBuffer = true;
	for (auto& SectionStr : ReceivedRawBuffer)
	{
		if (SectionStr.IsEmpty())
		{
			bParseBuffer = false;
		}
	}
	
	if (bParseBuffer)
	{
		FString StrRawBufferAll;
		for (const FString& SectionStr : ReceivedRawBuffer)
		{
			StrRawBufferAll += SectionStr;
		}
		TArray<FString> StrSections;
		StrRawBufferAll.ParseIntoArray(StrSections, TEXT("\r"), true);

		DsActorInfo.Empty();

		if (StrSections.Num() > 0)
		{
			for (int32 i = 0; i < StrSections.Num(); i++)
			{
				TArray<FString> StrSectionLines;
				StrSections[i].ParseIntoArray(StrSectionLines, TEXT("\n"), true);
				if (StrSectionLines.Num() > 0)
				{
					DsActorInfo.Add(StrSectionLines);
				}
			}
		}
		else
		{
			TArray<FString> StrSectionLines;
			DataInfo.ParseIntoArray(StrSectionLines, TEXT("\n"), true);
			DsActorInfo.Add(StrSectionLines);
		}
	}
}

void UNeonAIDebugSubsystem::DrawDebugActorData(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}

	if (UNeonDebugImGuiBase* Debugger = FindOrCreateDebugger(Actor->GetClass()))
	{
		Debugger->DrawImGui();

		if (UNeonActorDebugImGui* ActorDebugger = Cast<UNeonActorDebugImGui>(Debugger))
		{
			ActorDebugger->DrawClientActorData(Actor);
		}
	}
}

void UNeonAIDebugSubsystem::GetAllActorsOfClass(TSubclassOf<AActor> Class, TArray<AActor*>& OutActors) const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AActor> It(World, Class); It; ++It)
		{
			OutActors.Add(*It);
		}
	}
}

void UNeonAIDebugSubsystem::SetDebugActor(AActor* Actor)
{
	if (ClientGameplayDebuggerReplicator)
	{
		if (CachedDebugActor != Actor)
		{
			CachedDebugActor = Actor;
			ClientGameplayDebuggerReplicator->SetDebugActor(Actor);
		}
	}
}

UNeonDebugImGuiBase* UNeonAIDebugSubsystem::FindOrCreateDebugger(TSubclassOf<AActor> ActorClass)
{
	UNeonDebugImGuiBase* Debugger = nullptr;
	for (const FNeonAIDebugActorClassConfig& Config : ActorClassDebuggerArray)
	{
		if (ActorClass->IsChildOf(Config.ActorClass))
		{
			TSubclassOf<UNeonDebugImGuiBase> DebuggerClass = Config.DebuggerClass;
			
			if (DebuggerMap.Contains(DebuggerClass))
			{
				Debugger = DebuggerMap[DebuggerClass];
			}
			else
			{
				Debugger = NewObject<UNeonDebugImGuiBase>(this, DebuggerClass.Get());
				Debugger->Initialize();
				DebuggerMap.Add(DebuggerClass, Debugger);
			}
			break;
		}
	}
	
	return Debugger;
}

void UNeonAIDebugSubsystem::SetSelectedActor(AActor* InActor)
{
	if (CachedSelectedActor != InActor)
	{
		// 清理上一个被选中的Actor身上的Indicator
		if (CachedSelectedActor.IsValid())
		{
			RemoveDebugIndicatorFromActor(CachedSelectedActor.Get());
		}
		CachedSelectedActor = InActor;

		if (CachedSelectedActor.IsValid())
		{
			AddDebugIndicatorToActor(CachedSelectedActor.Get());
		}
		// 添加新的Indicator
	}
}

bool UNeonAIDebugSubsystem::AddDebugIndicatorToActor(AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC)
	{
		return false;
	}

	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
	if (!LyraPC)
	{
		return false;
	}
	ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
	if (!Manager)
	{
		return false;
	}
	UIndicatorDescriptor* Indicator = NewObject<UIndicatorDescriptor>(Manager);
	
	Indicator->SetSceneComponent(Actor->GetRootComponent());
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Actor))
	{
		Indicator->SetSceneComponent(AICharacter->GetMesh());
	}
	
	if (Indicator->GetSceneComponent() && Indicator->GetSceneComponent()->DoesSocketExist("head"))
	{
		Indicator->SetComponentSocketName("head");
	}
	
	Indicator->SetIndicatorClass(UNeonAIDebugSettings::Get()->DebugIndicatorClass);
	
	Manager->AddIndicator(Indicator);
	DebugIndicatorMap.Add(Actor, Indicator);
	return true;
}

bool UNeonAIDebugSubsystem::RemoveDebugIndicatorFromActor(AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}
	
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC)
	{
		return false;
	}

	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
	if (!LyraPC)
	{
		return false;
	}
	ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
	if (!Manager)
	{
		return false;
	}
	
	if (DebugIndicatorMap.Contains(Actor))
	{
		Manager->RemoveIndicator(DebugIndicatorMap[Actor].Get());
		return true;
	}

	return false;
}

void UNeonAIDebugSubsystem::SortActorList()
{
	auto GetDistance = [](TWeakObjectPtr<AActor> A)->float
	{
		return UNeonActorDebugImGui::GetDistanceToLocalPlayerCamera(A);
	};

	CachedActorsOfClass.Sort([this, &GetDistance](const TWeakObjectPtr<AActor>& L, const TWeakObjectPtr<AActor>& R)
	{
		if (!L.IsValid() || !R.IsValid()) return R.IsValid();
		switch (CurrentSortKey)
		{
			case EActorSortKey::Name:
			{
				const int32 Cmp = FCString::Stricmp(*L->GetName(), *R->GetName());
				return bSortAscending ? (Cmp < 0) : (Cmp > 0);
			}
			case EActorSortKey::Distance:
			{
				float DL = GetDistance(L);
				float DR = GetDistance(R);
				return bSortAscending ? (DL < DR) : (DL > DR);
			}
			case EActorSortKey::LocalRole:
			{
				ENetRole RL = L->GetLocalRole();
				ENetRole RR = R->GetLocalRole();
				return bSortAscending ? (RL < RR) : (RL > RR);
			}
			case EActorSortKey::RemoteRole:
			{
				ENetRole RL = L->GetRemoteRole();
				ENetRole RR = R->GetRemoteRole();
				return bSortAscending ? (RL < RR) : (RL > RR);
			}
		}
		return true;
	});
}

void UNeonAIDebugSubsystem::DrawActorRightTabs(AActor* Actor)
{
	if (!Actor) return;
	FString TabBarId = FString::Printf(TEXT("ActorTabs##%p"), Actor);
	if (ImGui::BeginTabBar(TCHAR_TO_ANSI(*TabBarId)))
	{
		if (ImGui::BeginTabItem("Overview"))
		{
			DrawDebugActorData(Actor);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Components"))
		{
			TInlineComponentArray<UActorComponent*> Components;
			Actor->GetComponents(Components);
			if (ImGui::BeginTable("CompTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_NoSavedSettings))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Active", ImGuiTableColumnFlags_WidthFixed, 60.0f);
				ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();
				for (UActorComponent* Comp : Components)
				{
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%s", TCHAR_TO_ANSI(*Comp->GetName()));
					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%s", Comp->IsActive() ? "Yes" : "No");
					ImGui::TableSetColumnIndex(2);
					ImGui::Text("%s", TCHAR_TO_ANSI(*Comp->GetClass()->GetName()));
				}
				ImGui::EndTable();
			}
			ImGui::EndTabItem();
		}

		// Extra tabs provided by custom debuggers
		if (UNeonDebugImGuiBase* Debugger = FindOrCreateDebugger(Actor->GetClass()))
		{
			if (UNeonActorDebugImGui* ActorDebugger = Cast<UNeonActorDebugImGui>(Debugger))
			{
				// Legacy single "Extra" tab
				if (ImGui::BeginTabItem("Extra"))
				{
					ActorDebugger->DrawActorExtraTabs(Actor);
					ImGui::EndTabItem();
				}
				// New dynamic tabs
				TArray<FName> CustomTabs;
				ActorDebugger->GetCustomTabNames(CustomTabs);
				for (const FName& TabName : CustomTabs)
				{
					FString TabLabel = TabName.ToString();
					if (ImGui::BeginTabItem(TCHAR_TO_ANSI(*TabLabel)))
					{
						ActorDebugger->DrawCustomTab(TabName, Actor);
						ImGui::EndTabItem();
					}
				}
			}
		}

		// Dedicated DS Info tab: show DS-side data parsed for this actor
		if (ImGui::BeginTabItem("DS Info"))
		{
			const bool bNameMatch = (CachedDsDebugActorName == Actor->GetName());
			if (!bNameMatch)
			{
				ImGui::TextDisabled("No DS data for this actor yet.");
				ImGui::EndTabItem();
			}
			else
			{
				if (DsActorInfo.Num() == 0)
				{
					ImGui::TextDisabled("DS data buffer is empty.");
				}
				else
				{
					if (ImGui::BeginTable("DSInfoTable", 1, ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings))
					{
						for (const TArray<FString>& SectionLines : DsActorInfo)
						{
							ImGui::TableNextRow();
							ImGui::TableSetColumnIndex(0);
							for (const FString& Line : SectionLines)
							{
								ImGui::TextUnformatted(TCHAR_TO_ANSI(*Line));
							}
							ImGui::Separator();
						}
						ImGui::EndTable();
					}
				}
				ImGui::EndTabItem();
			}
		}
 
		ImGui::EndTabBar();
	}
}

void UNeonAIDebugSubsystem::LoadLayoutConfig()
{
	LeftPaneWidth = SavedLeftPaneWidth;
	bShowAllActorsDetails = SavedShowAllActorsDetails;
	FCStringAnsi::Strncpy(DebugActorClassName, TCHAR_TO_ANSI(*SavedDebugActorClassName), IM_ARRAYSIZE(DebugActorClassName));
}

void UNeonAIDebugSubsystem::SaveLayoutConfig()
{
	SavedLeftPaneWidth = LeftPaneWidth;
	SavedShowAllActorsDetails = bShowAllActorsDetails;
	SavedDebugActorClassName = ANSI_TO_TCHAR(DebugActorClassName);
	SaveConfig();
}

void UNeonAIDebugSubsystem::TickSelectActor()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!bIsSelectingActor)
	{
		return;
	}

	const auto LocalPlayerController = World->GetFirstPlayerController();
	if (!LocalPlayerController)
	{
		return;
	}
	
	float MousePosX, MousePosY;
	LocalPlayerController->GetMousePosition(MousePosX, MousePosY);

	FVector OutWorldPos, OutWorldDir;
	UGameplayStatics::DeprojectScreenToWorld(LocalPlayerController, {MousePosX, MousePosY}, OutWorldPos, OutWorldDir);

	FHitResult OutHit;
	World->LineTraceSingleByChannel(OutHit, OutWorldPos, OutWorldPos + OutWorldDir * 10000.f, SelectActorChannel);
	ViewHitActor = OutHit.GetActor();
}

void UNeonAIDebugSubsystem::BeginSelectActor()
{
	UWorld *World = GetWorld();
	if (!World)
	{
		return;
	}

	bIsSelectingActor = true;
	const auto LocalPlayerController = World->GetFirstPlayerController();
}

void UNeonAIDebugSubsystem::EndSelectActor()
{
	bIsSelectingActor = false;
}

bool UNeonAIDebugSubsystem::PassesFilter(TWeakObjectPtr<AActor> Actor) const
{
	if (!Actor.IsValid()) return false;
	if (ActorSearchFilter[0] == '\0') return true;
	const FString& Name = Actor->GetName();
	FString Filter(ActorSearchFilter);
	return Name.Contains(Filter);
}

void UNeonAIDebugSubsystem::SelectFromViewHit()
{
	if (!ViewHitActor.IsValid()) return;
	SetSelectedActor(ViewHitActor.Get());
	//CachedSelectedActor = ViewHitActor;
	SelectedActorIndex = INDEX_NONE;
	for (int32 i = 0; i < CachedActorsOfClass.Num(); ++i)
	{
		if (CachedActorsOfClass[i].Get() == CachedSelectedActor.Get())
		{
			SelectedActorIndex = i;
			break;
		}
	}
}

void UNeonAIDebugSubsystem::HandlePlayerLogin(AGameModeBase* GameMode, APlayerController* PlayerController)
{
	if (!PlayerController) return;
	
	if (UWorld* World = GetWorld())
	{
		ANeonAIGameplayDebuggerReplicator* Replicator = World->SpawnActorDeferred<ANeonAIGameplayDebuggerReplicator>(ANeonAIGameplayDebuggerReplicator::StaticClass(), FTransform::Identity);
		if (Replicator)
		{
			Replicator->SetReplicatorOwner(PlayerController);
			Replicator->FinishSpawning(FTransform::Identity, true);
			GameplayDebuggerReplicators.Add(Replicator);
		}
	}
}

void UNeonAIDebugSubsystem::HandlePlayerLogout(AGameModeBase* GameMode, AController* Controller)
{
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		for (int32 i = GameplayDebuggerReplicators.Num() - 1; i >= 0; --i)
		{
			if (GameplayDebuggerReplicators[i]->GetReplicatorOwner() == PlayerController)
			{
				GameplayDebuggerReplicators[i]->Destroy();
				GameplayDebuggerReplicators.RemoveAt(i);
			}
		}
	}
}
