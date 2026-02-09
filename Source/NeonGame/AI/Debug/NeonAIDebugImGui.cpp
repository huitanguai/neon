#include "NeonAIDebugImGui.h"

#include "BlackboardKeyType_GameplayTag.h"
#include "AI/NeonAISettings.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/NetDriver.h"
#include "Engine/PackageMapClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void ANeonAIImGuiActorBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetNetMode() == NM_Client || GetNetMode() == NM_Standalone)
	{
		const ImGui::FScopedContext ScopedContext;
		if (ScopedContext)
		{
			ImGui::ShowDemoWindow();
		}
	}
}

FString UNeonActorDebugImGui::GetNetModeString(ENetMode InMode)
{
	switch (InMode)
	{
		case NM_Client:
			return TEXT("Client");
		case NM_Standalone:
			return TEXT("Standalone");
		case NM_DedicatedServer:
			return TEXT("DedicatedServer");
		case NM_ListenServer:
			return TEXT("ListenServer");
		default:
			return TEXT("Unknown");
	}
}

FNetworkGUID UNeonActorDebugImGui::GetActorNetGUID(TWeakObjectPtr<AActor> InActor)
{
	if (!InActor.IsValid())
		return FNetworkGUID();
	const UWorld* World = InActor->GetWorld();
	if (!World)
		return FNetworkGUID();
	// 取得当前世界的 NetDriver（也可用 Actor->GetNetDriverName() 去找指定驱动）
	const UNetDriver* NetDriver = World->GetNetDriver();
	if (!NetDriver)
		return FNetworkGUID();
	// 客户端：通过 ServerConnection
	if (NetDriver->GuidCache)
	{
		FNetworkGUID NetworkGUID = NetDriver->GuidCache->GetNetGUID(InActor.Get());
		return NetworkGUID;
	}
	return FNetworkGUID();
}

float UNeonActorDebugImGui::GetDistanceToLocalPlayerCamera(TWeakObjectPtr<AActor> InActor)
{
	if (!InActor.IsValid())
		return -1.0f;
	
	const APlayerController* LocalPlayerController = UGameplayStatics::GetPlayerController(InActor->GetWorld(), 0);
	if (!LocalPlayerController)
		return -1.0f;
	
	FVector CameraLocation;
	FRotator CameraRotation;
	LocalPlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);
	
	const FVector ActorLocation = InActor->GetActorLocation();
	return (CameraLocation - ActorLocation).Size2D();
}

void UNeonActorDebugImGui::DrawClientActorData(TWeakObjectPtr<AActor> InActor)
{
#if !PLATFORM_LINUX
	if (!InActor.IsValid())
	{
		return;
	}
	
	ImGui::Separator();

	const FString& ActorName = InActor->GetName();
	
	ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(2 / 7.0f, 0.6f, 0.6f));
	ImGui::Text("ActorName: %s", TCHAR_TO_ANSI(*ActorName));
	ImGui::PopStyleColor();

	ImGui::Text("Location: %s Actor Hidden: %s", TCHAR_TO_ANSI(*InActor->GetActorLocation().ToCompactString()), InActor->IsHidden() ? "True" : "False");

	const float DistanceToCamera = GetDistanceToLocalPlayerCamera(InActor);
	if (DistanceToCamera >= 0.0f)
	{
		ImGui::Text("DistanceToCamera: %.2f", DistanceToCamera);
	}

	FString DebugString = FString::Printf(TEXT("ActorTickEnabled: %s TickInterval: %.2f EnableCollision: %s"),
		InActor->IsActorTickEnabled() ? TEXT("True") : TEXT("False"), InActor->GetActorTickInterval(), InActor->GetActorEnableCollision() ? TEXT("True") : TEXT("False"));
	ImGui::Text("%s", TCHAR_TO_ANSI(*DebugString));

	ENetRole LocalRole = InActor->GetLocalRole();
	ENetRole RemoteRole = InActor->GetRemoteRole();
	const FNetworkGUID& ActorGUID = GetActorNetGUID(InActor);
	const FString& ActorGUIDString = ActorGUID.ToString();
	DebugString = FString::Printf(TEXT("IsReplicated: %s, NetMode : %s, LocalRole: %s, RemoteRole: %s, ActorGUID: %s"),
		InActor->GetIsReplicated() ? TEXT("True") : TEXT("False"), *GetNetModeString(InActor->GetNetMode()), *UEnum::GetValueAsString(LocalRole), *UEnum::GetValueAsString(RemoteRole), *ActorGUIDString);
	ImGui::Text("%s", TCHAR_TO_ANSI(*DebugString));

	ImGui::Separator();

#endif
}

void UNeonActorDebugImGui::GetDSActorData(TWeakObjectPtr<AActor> InActor, FString& OutData)
{
	if (!InActor.IsValid())
	{
		return;
	}

	OutData += TEXT("\r\n");
	OutData += TEXT("BaseActor:\n");

	FString DataString = FString::Printf(TEXT("Actor Name: %s\t, Location: %s\t, Actor Hidden: %s"), *InActor->GetName(), *InActor->GetActorLocation().ToCompactString(), InActor->IsHidden() ? TEXT("True") : TEXT("False"));
	OutData += DataString;
	OutData += TEXT("\n");

	DataString = FString::Printf(TEXT("ActorTickEnabled: %s TickInterval: %.2f EnableCollision: %s"),
		InActor->IsActorTickEnabled() ? TEXT("True") : TEXT("False"), InActor->GetActorTickInterval(), InActor->GetActorEnableCollision() ? TEXT("True") : TEXT("False"));
	OutData += DataString;
	OutData += TEXT("\n");

	ENetRole LocalRole = InActor->GetLocalRole();
	ENetRole RemoteRole = InActor->GetRemoteRole();
	const FNetworkGUID& ActorGUID = GetActorNetGUID(InActor);
	const FString& ActorGUIDString = ActorGUID.ToString();
	DataString = FString::Printf(TEXT("IsReplicated: %s, NetMode : %s, LocalRole: %s, RemoteRole: %s, ActorGUID: %s"),
		InActor->GetIsReplicated() ? TEXT("True") : TEXT("False"), *GetNetModeString(InActor->GetNetMode()), *UEnum::GetValueAsString(LocalRole), *UEnum::GetValueAsString(RemoteRole), *ActorGUIDString);
	OutData += DataString;
	OutData += TEXT("\n");

	OutData += TEXT("\r\n");
}

namespace UE::Neon::Debug
{
	static FName BuffTabName = FName("Buff");
}

void UNeonCharacterDebugImGui::GetCustomTabNames(TArray<FName>& OutTabs)
{
	Super::GetCustomTabNames(OutTabs);
	OutTabs.Add(UE::Neon::Debug::BuffTabName);
}

void UNeonCharacterDebugImGui::DrawCustomTab(const FName& TabName, TWeakObjectPtr<AActor> InActor)
{
	Super::DrawCustomTab(TabName, InActor);
	if (TabName == UE::Neon::Debug::BuffTabName)
	{
		DrawBuffTab(InActor);
	}
}

void UNeonCharacterDebugImGui::DrawBuffTab(TWeakObjectPtr<AActor> InActor)
{
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(InActor.Get());
	if (!Character)
	{
		return;
	}

	const TMap<ENeonBuffType,TObjectPtr<UNeonBuffBase>>& BuffMap = Character->GetClientCurrentOwnedBuffsMap();

	ImGui::Text("Buff List:");

	if (BuffMap.Num() == 0)
	{
	    ImGui::Text("  (No Buffs)");
	    return;
	}

	const UEnum* BuffTypeEnum = StaticEnum<ENeonBuffType>();

	// 滚动区域，避免 Buff 太多 UI 高度过大
	ImGui::BeginChild("BuffsChild", ImVec2(0, 250.0f), true);

	for (const TPair<ENeonBuffType, TObjectPtr<UNeonBuffBase>>& Pair : BuffMap)
	{
	    ENeonBuffType BuffType = Pair.Key;
	    UNeonBuffBase* Buff = Pair.Value.Get();
	    if (!Buff)
	    {
	        continue;
	    }

	    // 枚举转字符串
	    FString BuffTypeName = BuffTypeEnum
	        ? BuffTypeEnum->GetNameStringByValue(static_cast<int64>(BuffType))
	        : TEXT("Unknown");

	    // 每个 BuffType 用一个 CollapsingHeader，当分类使用
	    if (ImGui::CollapsingHeader(TCHAR_TO_ANSI(*BuffTypeName)))
	    {
	        // 基础字段
	        ImGui::BulletText("BuffType: %s", TCHAR_TO_ANSI(*BuffTypeName));
	        ImGui::BulletText("AddID: %d", Buff->AddID);
	        ImGui::BulletText("CurrentStacks: %.1f", Buff->CurrentStacks);
	        ImGui::BulletText("RemainingTime: %.2fs", Buff->RemainingTime);
	        ImGui::BulletText("ValuePerStack: %.2f", Buff->ValuePerStack);
	        ImGui::BulletText("TickInterval: %.2fs", Buff->TickInterval);
	        ImGui::BulletText("LastTickTime: %.2f", Buff->LastTickTime);

	        ImGui::Separator();
	        ImGui::BulletText("DamageMultiplier: %.2f", Buff->DamageMultiplier);
	        ImGui::BulletText("OverrideSameTeamDamageMultiplier: %.2f", Buff->OverrideSameTeamDamageMultiplier);

	        // Owner / Instigator 信息
	        AActor* OwnerActor = Buff->Owner.Get();
	        AActor* InstigatorActor = Buff->Instigator.Get();

	        FString OwnerName = OwnerActor ? OwnerActor->GetName() : TEXT("None");
	        FString InstigatorName = InstigatorActor ? InstigatorActor->GetName() : TEXT("None");

	        ImGui::Separator();
	        ImGui::BulletText("Owner: %s", TCHAR_TO_ANSI(*OwnerName));
	        ImGui::BulletText("Instigator: %s", TCHAR_TO_ANSI(*InstigatorName));

	        // 状态图标相关
	        ImGui::Separator();
	        ImGui::BulletText("ShowStatusIcon: %s", Buff->bShowStatusIcon ? "True" : "False");
	        if (Buff->bShowStatusIcon)
	        {
	            FString IconPathStr = Buff->BuffIconPath.ToString();
	            ImGui::BulletText("BuffIconPath: %s", TCHAR_TO_ANSI(*IconPathStr));

	            // 显示一下 Icon 的颜色值（RGBA）
	            const FLinearColor& C = Buff->BuffIconColor;
	            ImGui::BulletText("BuffIconColor: R=%.2f G=%.2f B=%.2f A=%.2f", C.R, C.G, C.B, C.A);
	        }

	        // 屏幕效果相关
	        ImGui::Separator();
	        ImGui::BulletText("ApplyScreenEffect: %s", Buff->bIsApplyScreenEffect ? "True" : "False");
	        if (Buff->bIsApplyScreenEffect)
	        {
	            FString TagStr = Buff->ScreenEffectTag.ToString();
	            ImGui::BulletText("ScreenEffectTag: %s", TCHAR_TO_ANSI(*TagStr));
	        }

	        // 音效相关
	        ImGui::Separator();
	        ImGui::BulletText("PostAKEventWhenAddBuff: %s", Buff->bIsPostAKEventWhenAddBuff ? "True" : "False");
	        if (Buff->bIsPostAKEventWhenAddBuff && Buff->BuffAkEvent)
	        {
	            FString AkName = Buff->BuffAkEvent->GetName();
	            ImGui::BulletText("BuffAkEvent: %s", TCHAR_TO_ANSI(*AkName));
	        }

	        // 如果 FBuffContext 里有你想看的信息，也可以在这里展开
	        // ImGui::Separator();
	        // ImGui::Text("BuffContext: ...");
	    }
	}
	ImGui::EndChild();
}

namespace UE::NeonAI::Debug
{
	static FName StateTabName = FName("State");
	static FName AbilityTabName = FName("Ability");
}

void UNeonAICharacterDebugImGui::DrawClientActorData(TWeakObjectPtr<AActor> InActor)
{
	Super::DrawClientActorData(InActor);

	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor.Get());
	if (!AICharacter)
	{
		return;
	}

	ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(2 / 7.0f, 0.6f, 0.6f));
	ImGui::Text("Health: %f", AICharacter->GetHealth());
	ImGui::SameLine();
	ImGui::Text("\tMaxHealth: %f", AICharacter->GetMaxHealth());
	ImGui::PopStyleColor();

	if (const auto CMC = Cast<UNeonAICharacterMovementComponent>(AICharacter->GetCharacterMovement()))
	{
		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV( 3 / 7.0f, 0.6f, 0.6f));
		ImGui::Text("UseVirtualRootMotion: %s", TCHAR_TO_ANSI(CMC->bUseVirtualRootMotion ? TEXT("True") : TEXT("False")));
		ImGui::SameLine();
		ImGui::Text("\tMovePattern: %s", TCHAR_TO_ANSI(*CMC->GetMovementPatternPresetName().ToString()));
		ImGui::PopStyleColor();
	}
}

void UNeonAICharacterDebugImGui::GetCustomTabNames(TArray<FName>& OutTabs)
{
	Super::GetCustomTabNames(OutTabs);
	OutTabs.Add(UE::NeonAI::Debug::StateTabName);
	OutTabs.Add(UE::NeonAI::Debug::AbilityTabName);
}

void UNeonAICharacterDebugImGui::DrawCustomTab(const FName& TabName, TWeakObjectPtr<AActor> InActor)
{
	Super::DrawCustomTab(TabName, InActor);
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor.Get());
	if (!AICharacter)
	{
		return;
	}

	if (TabName == UE::NeonAI::Debug::StateTabName)
	{
		DrawStateTab(InActor);
	}
	else if (TabName == UE::NeonAI::Debug::AbilityTabName)
	{
		DrawAbilityTab(InActor);
	}
}

void UNeonAICharacterDebugImGui::GetDSActorData(TWeakObjectPtr<AActor> InActor, FString& OutData)
{
	Super::GetDSActorData(InActor, OutData);
	
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor.Get());
	if (!AICharacter)
	{
		return;
	}

	OutData += FString::Printf(TEXT("Health: %.2f\n"), AICharacter->GetHealth());
	
	if (const auto CMC = Cast<UNeonAICharacterMovementComponent>(AICharacter->GetCharacterMovement()))
	{
		if (CMC->bUseVirtualRootMotion)
		{

			const FString InputDirString = StaticEnum<EInputDirection>()->GetNameStringByIndex(static_cast<int32>(CMC->InputDirection));
			OutData += InputDirString + "\n";
			OutData += "\tRotationModeTag: " + AICharacter->GetCurrentRotationModeGameplayTag().ToString() + "\n";
			OutData += "\tStanceTag: " + AICharacter->GetCurrentStanceGameplayTag().ToString() + "\n";
			OutData += "\tGaitTag: " + AICharacter->GetCurrentGaitGameplayTag().ToString() + "\n";
		}
		OutData += FString::Printf(TEXT("MovePattern: %s\n"), *CMC->GetMovementPatternPresetName().ToString());
	}

	if (ANeonAIController* AIController = Cast<ANeonAIController>(AICharacter->GetController()))
	{
		if (UBlackboardComponent* BlackboardComponent = Cast<UBlackboardComponent>(AIController->GetBlackboardComponent()))
		{
			if (const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get())
			{
				FString TargetActorStr = BlackboardComponent->GetValueAsString(BehaviorSettings->TargetKeyName);
				OutData += FString::Printf(TEXT("TargetActor: %s\n"), *TargetActorStr);
				FString CurrentStateStr = BlackboardComponent->GetValue<UBlackboardKeyType_GameplayTag>(BehaviorSettings->BehaviorStateKeyName).ToString();
				OutData += FString::Printf(TEXT("CurrentState: %s\n"), *CurrentStateStr);
			}
		}
		
		if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(AIController->GetBrainComponent()))
		{
			FString BehaviorTreeString = BehaviorTreeComponent->GetCurrentTree() ? BehaviorTreeComponent->GetCurrentTree()->GetName() : TEXT("None");
			OutData += "\tBehaviorTree: " + BehaviorTreeString + "\n";

			FString BehaviorTreeNodeString = BehaviorTreeComponent->GetActiveNode() ? BehaviorTreeComponent->GetActiveNode()->GetName() : TEXT("None");
			OutData += "\tBehaviorTreeNode: " + BehaviorTreeNodeString + "\n";
		}
	}
}

void UNeonAICharacterDebugImGui::DrawStateTab(TWeakObjectPtr<AActor> InActor)
{
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor.Get());
	if (!AICharacter)
	{
		return;
	}

	if (UNeonAIStateManageComponent* StateManageComponent = AICharacter->GetAIStateManageComponent())
	{
		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(3 / 7.0f, 0.6f, 0.6f));
		ImGui::Text("%s", TCHAR_TO_ANSI(*StateManageComponent->GetStateDebugString()));
		ImGui::PopStyleColor();
	}
}

void UNeonAICharacterDebugImGui::DrawAbilityTab(TWeakObjectPtr<AActor> InActor)
{
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InActor.Get());
	if (!AICharacter)
	{
		return;
	}

	if (UNeonAIAbilitySystemComponent* AbilityManageComponent = Cast<UNeonAIAbilitySystemComponent>(AICharacter->GetAbilitySystemComponent()))
	{
		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(4 / 7.0f, 0.6f, 0.6f));
		ImGui::Text("OwnTags:");
		FGameplayTagContainer AbilityTags;
		AbilityManageComponent->GetOwnedGameplayTags(AbilityTags);
		for (const FGameplayTag& Tag : AbilityTags)
		{
			ImGui::Text("%s", TCHAR_TO_ANSI(*Tag.ToString()));
		}
		ImGui::PopStyleColor();
	}
}

void UNeonAICharacterDebugImGui::DrawAnimTab(TWeakObjectPtr<AActor> InActor)
{
}
