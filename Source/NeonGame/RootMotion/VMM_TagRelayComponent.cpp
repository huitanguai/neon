// TagRelayComponent.cpp

#include "VMM_TagRelayComponent.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Engine/Engine.h" // For GEngine->AddOnScreenDebugMessage
#include "VMM_AnimInstance.h"
#include "GameplayTagContainer.h"  // 包含FGameplayTagContainer
#include "GameFramework/Character.h" // For CharacterOwner
#include "Components/SkeletalMeshComponent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "VMM_Types.h"
#include "VMM_GameplayAbility_Locomotion.h"
#include "Tools/NeonLogSetting.h"


UAbilitySystemComponent* UTagRelayComponent::GetOwnerASC() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	// 1️⃣ 优先：直接找挂在 Owner 上的 ASC 组件
	if (UAbilitySystemComponent* ASC = Owner->FindComponentByClass<UAbilitySystemComponent>())
	{
		return ASC;
	}

	// 2️⃣ 其次：Owner 实现了 IAbilitySystemInterface 的情况
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
	{
		return ASI->GetAbilitySystemComponent();
	}

	// 3️⃣ 兜底：用模板 GetComponents 再扫一次
	{
		TArray<UAbilitySystemComponent*> ASCArray;
		Owner->GetComponents<UAbilitySystemComponent>(ASCArray); // 注意：这里是“通过参数输出”

		if (ASCArray.Num() > 0)
		{
			return ASCArray[0];
		}
	}

	return nullptr;
}

void UTagRelayComponent::SetLocomotionStatus(ELocomotionStatus InStatus, bool bAlsoUpdateAbility)
{
	// 1）先改动画实例，让表现立刻生效
	if (UVMM_AnimInstance* VMMAnim = GetVMMAnimInstance())
	{
		VMMAnim->SetLocomotionStatus(InStatus);
	}

	// 只想改 AnimBP，不想动 GA 的话，可以在蓝图里把 bAlsoUpdateAbility 设成 false
	if (!bAlsoUpdateAbility)
	{
		return;
	}

	// 2）同步修改正在运行的 Locomotion GA
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (!ASC)
	{
		return;
	}

	// 通过“类”找到对应的 AbilitySpec
	FGameplayAbilitySpec* Spec =
		ASC->FindAbilitySpecFromClass(UVMM_GameplayAbility_Locomotion::StaticClass());
	if (!Spec || !Spec->Ability)
	{
		return;
	}

	// ✅ 推荐用法：
	// 优先按“实例化能力”处理（InstancedPerActor / InstancedPerExecution）
	const TArray<UGameplayAbility*> Instances = Spec->GetAbilityInstances();

	if (Instances.Num() > 0)
	{
		// 有实例：逐个更新
		for (UGameplayAbility* AbilityInstance : Instances)
		{
			if (UVMM_GameplayAbility_Locomotion* LocomotionGA =
					Cast<UVMM_GameplayAbility_Locomotion>(AbilityInstance))
			{
				LocomotionGA->SetLocomotionStatus(InStatus);
			}
		}
	}
	else
	{
		// ⚠️ 兜底：万一有人把这个 GA 设成了非实例化（老工程 / 配置错误）
		// 就直接作用在 CDO 上，保证逻辑还能跑，但最好以后都用 InstancedPerActor
		if (UVMM_GameplayAbility_Locomotion* CDO =
				Cast<UVMM_GameplayAbility_Locomotion>(Spec->Ability))
		{
			CDO->SetLocomotionStatus(InStatus);
		}
	}
}

UVMM_AnimInstance* UTagRelayComponent::GetVMMAnimInstance() const
{
	AActor *Owner = GetOwner();
	if (!Owner){return nullptr;}
	if (ANeonCharacterBase* NEONOwner=Cast<ANeonCharacterBase>(Owner))
	{
		if (USkeletalMeshComponent* MeshComp= NEONOwner->GetMesh())
		{
			 return  Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
		}
	}
	return nullptr;
}


UTagRelayComponent::UTagRelayComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SourceASC = nullptr;
	TargetASC = nullptr;
}

void UTagRelayComponent::InitializeRelay(
	UAbilitySystemComponent* InSourceASC,
	UAbilitySystemComponent* InTargetASC)
{
	UnregisterAll(); // 防止重复初始化

	SourceASC = InSourceASC;
	TargetASC = InTargetASC;

	if (!SourceASC || TagMap.Num() == 0)
	{
		return;
	}

	// 一般只在服务器上修改 Tag
	if (AActor* Owner = GetOwner())
	{
		if (!Owner->HasAuthority())
		{
			return;
		}
	}

	RegisterAll();
}


void UTagRelayComponent::BindTagSwitchOnASC(
    UAbilitySystemComponent* ASC,
    const TMap<FGameplayTag, FGameplayTag>& TagSwitchMap)
{
    NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] BindTagSwitchOnASC Called. Owner=%s ASC=%s MapNum=%d"),
        *GetNameSafe(GetOwner()),
        *GetNameSafe(ASC),
        TagSwitchMap.Num());

    if (!ASC || TagSwitchMap.Num() == 0)
    {
        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Early exit: ASC is null or TagSwitchMap empty."));
        return;
    }

    // （建议）只在服务器上改 Tag
    if (const AActor* Avatar = ASC->GetAvatarActor())
    {
        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] ASC Avatar=%s Role=%d (0=None 1=SimProxy 2=AutonomousProxy 3=Authority)"),
            *GetNameSafe(Avatar),
            (int32)Avatar->GetLocalRole());

        if (!Avatar->HasAuthority())
        {
            NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Not Authority, skip binding on this ASC."));
            return;
        }
    }

    // 收集所有「目标 Tag」（Monster.Gait.*），用于后面一键清空
    TArray<FGameplayTag> AllTargetTags;
    AllTargetTags.Reserve(TagSwitchMap.Num());
    for (const TPair<FGameplayTag, FGameplayTag>& Pair : TagSwitchMap)
    {
        if (Pair.Value.IsValid())
        {
            AllTargetTags.AddUnique(Pair.Value);
        }
    }

    // 遍历每个映射关系并注册回调
    for (const TPair<FGameplayTag, FGameplayTag>& Pair : TagSwitchMap)
    {
        const FGameplayTag SourceTag = Pair.Key;   // Locomotion.Gait.*
        const FGameplayTag TargetTag = Pair.Value; // Monster.Gait.*

        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]   Mapping: %s -> %s  (ValidSrc=%d ValidDst=%d)"),
            *SourceTag.ToString(),
            *TargetTag.ToString(),
            SourceTag.IsValid() ? 1 : 0,
            TargetTag.IsValid() ? 1 : 0);

        if (!SourceTag.IsValid() || !TargetTag.IsValid())
        {
            NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]   Skip mapping because tag invalid."));
            continue;
        }

        ASC->RegisterGameplayTagEvent(SourceTag, EGameplayTagEventType::NewOrRemoved)
            .AddLambda(
                [this, ASC, SourceTag, TargetTag, AllTargetTags](const FGameplayTag InTag, int32 NewCount)
                {
                    NEON_UE_LOG(this, LogNeonVMM, Warning,
                        TEXT("[TagRelay] >>> Callback fired. InTag=%s NewCount=%d Source=%s Target=%s"),
                        *InTag.ToString(),
                        NewCount,
                        *SourceTag.ToString(),
                        *TargetTag.ToString());

                    if (!ASC)
                    {
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    ASC is null in callback, abort."));
                        return;
                    }

                    if (InTag != SourceTag)
                    {
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    InTag != SourceTag, ignore."));
                        return;
                    }

                    if (bIsSwitchingTags)
                    {
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    Already switching tags, ignore to avoid recursion."));
                        return;
                    }

                    bIsSwitchingTags = true;

                    if (NewCount > 0)
                    {
                        // 1）先删掉 SourceTag（完全替换）
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    Remove SourceTag %s"), *SourceTag.ToString());
                        ASC->RemoveLooseGameplayTag(SourceTag);

                        // 2）清空所有 Monster.Gait.*（保证互斥）
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    Clear all target gait tags before adding new one"));
                        for (const FGameplayTag& TgtTag : AllTargetTags)
                        {
                            ASC->RemoveLooseGameplayTag(TgtTag);
                        }

                        // 3）只添加当前映射的 Monster.Gait.*
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    Add TargetTag %s"), *TargetTag.ToString());
                        ASC->AddLooseGameplayTag(TargetTag);
                    }
                    else // NewCount == 0：SourceTag 被外部清掉了
                    {
                        // 对应的 Monster.Gait.* 也一起移除，保持干净
                        NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay]    NewCount==0, remove TargetTag %s"), *TargetTag.ToString());
                        ASC->RemoveLooseGameplayTag(TargetTag);
                    }

                    bIsSwitchingTags = false;
                });
    }
}


void UTagRelayComponent::AddAndEnsureMutualExclusivity(UAbilitySystemComponent* ASC, const FGameplayTag& NewTag)
{
	if (!ASC)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] ASC is null, aborting AddAndEnsureMutualExclusivity."));
		return;
	}

	if (!NewTag.IsValid())
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] NewTag is invalid, aborting."));
		return;
	}

	// 1. 获取 ASC 当前所有 Tags
	FGameplayTagContainer OwnedTags;
	ASC->GetOwnedGameplayTags(OwnedTags);

	FString NewTagString = NewTag.ToString();

	// 2. 计算“分支”：去掉最后一级，比如 Monster.Gait.Sprint -> Monster.Gait
	int32 LastDotIndex = INDEX_NONE;
	if (!NewTagString.FindLastChar(TEXT('.'), LastDotIndex))
	{
		// 没有点（只有一级），那就没法按分支互斥，直接加上去
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] NewTag %s has no '.', skip mutual exclusivity."), *NewTagString);
		ASC->AddLooseGameplayTag(NewTag);
		return;
	}

	const FString NewBranch = NewTagString.Left(LastDotIndex);       // "Monster.Gait"
	const FString BranchPrefix = NewBranch + TEXT(".");              // "Monster.Gait."
	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] NewTag: %s, Branch: %s"), *NewTagString, *NewBranch);

	// 打印当前所有 Tag（可选）
	{
		FString CurrentTagsStr = TEXT("Current ASC Tags: ");
		for (const FGameplayTag& Tag : OwnedTags)
		{
			CurrentTagsStr += Tag.ToString() + TEXT(", ");
		}
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] %s"), *CurrentTagsStr);
	}

	// 3. 找出同一分支下的其他 Tag，准备移除
	FGameplayTagContainer TagsToRemove;
	for (const FGameplayTag& Tag : OwnedTags)
	{
		if (Tag == NewTag)
		{
			continue; // 正要添加的这个自己不用管
		}

		const FString TagString = Tag.ToString();

		// 同一分支：以 "Monster.Gait." 这种前缀开头
		if (TagString.StartsWith(BranchPrefix))
		{
			TagsToRemove.AddTag(Tag);
			NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Marking tag for removal in same branch: %s"), *TagString);
		}
	}

	// 4. 删除冲突的 Tag
	for (const FGameplayTag& Tag : TagsToRemove)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Removing conflicting tag: %s"), *Tag.ToString());
		ASC->RemoveLooseGameplayTag(Tag);
	}

	// 5. 添加新的 Tag
	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Adding new tag: %s"), *NewTagString);
	ASC->AddLooseGameplayTag(NewTag);
}





// 递归移除指定Tag以及该Tag下的所有子级
void UTagRelayComponent::RemoveTagAndChildren(UAbilitySystemComponent* ASC,
	const FGameplayTag& ParentTag)

{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// 获取当前 ASC 上所有的 Tags
	FGameplayTagContainer OwnedTags;
	AbilitySystemComponent->GetOwnedGameplayTags(OwnedTags);

	// 移除指定的父标签和它的所有子标签
	for (const FGameplayTag& Tag : OwnedTags)
	{
		if (Tag.ToString().StartsWith(ParentTag.ToString())) // 判断是否为父标签的子标签
		{
			NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Removing tag: %s"), *Tag.ToString());
			AbilitySystemComponent->RemoveLooseGameplayTag(Tag); // 移除标签
		}
	}

	// 移除父标签本身
	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] Removing parent tag: %s"), *ParentTag.ToString());
	AbilitySystemComponent->RemoveLooseGameplayTag(ParentTag);
}





void UTagRelayComponent::PrintLocomotionTags()
{
	// 获取角色的 Skeletal Mesh 组件
	USkeletalMeshComponent* MeshComponent = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	if (!MeshComponent)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[PrintLocomotionTags] MeshComponent is null!"));
		return;
	}

	// 获取当前的 AnimInstance
	UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance();
	if (!AnimInstance)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[PrintLocomotionTags] AnimInstance is null!"));
		return;
	}

	// 将 AnimInstance 转换为 VMM_AnimInstance
	UVMM_AnimInstance* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance);
	if (!VMMAnimInstance)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[PrintLocomotionTags] Failed to cast AnimInstance to VMM_AnimInstance!"));
		return;
	}

	// 获取 Locomotion Tags
	FGameplayTagContainer MatchingTags = VMMAnimInstance->CharacterOwner->GetLocomotionTags();

	// 打印所有 Tag 到输出日志
	NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[PrintLocomotionTags] Current Locomotion Tags:"));
	for (const FGameplayTag& Tag : MatchingTags)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[PrintLocomotionTags] - %s"), *Tag.ToString());
	}

	// 可选：在屏幕上显示这些标签（仅用于调试）
	FString TagsString = TEXT("Locomotion Tags: ");
	for (const FGameplayTag& Tag : MatchingTags)
	{
		TagsString += Tag.ToString() + TEXT(", ");
	}
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TagsString);
}


void UTagRelayComponent::RegisterAll()
{
	if (!SourceASC)
	{
		return;
	}

	RegisteredHandles.Empty();

	for (const TPair<FGameplayTag, FGameplayTag>& Pair : TagMap)
	{
		const FGameplayTag& SourceTag = Pair.Key;
		if (!SourceTag.IsValid())
		{
			continue;
		}

		FOnGameplayEffectTagCountChanged& Event =
			SourceASC->RegisterGameplayTagEvent(SourceTag, EGameplayTagEventType::NewOrRemoved);

		FDelegateHandle Handle = Event.AddUObject(this, &UTagRelayComponent::OnSourceTagChanged);
		RegisteredHandles.Add(SourceTag, Handle);
	}
}

void UTagRelayComponent::UnregisterAll()
{
	if (!SourceASC)
	{
		RegisteredHandles.Empty();
		return;
	}

	for (const TPair<FGameplayTag, FDelegateHandle>& Pair : RegisteredHandles)
	{
		const FGameplayTag& SourceTag = Pair.Key;
		const FDelegateHandle& Handle = Pair.Value;

		if (SourceTag.IsValid())
		{
			FOnGameplayEffectTagCountChanged& Event =
				SourceASC->RegisterGameplayTagEvent(SourceTag, EGameplayTagEventType::NewOrRemoved);

			Event.Remove(Handle);
		}
	}

	RegisteredHandles.Empty();
}

void UTagRelayComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterAll();
	Super::EndPlay(EndPlayReason);
}

void UTagRelayComponent::OnSourceTagChanged(const FGameplayTag InTag, int32 NewCount)
{
	if (!TargetASC)
	{
		return;
	}

	// 再次确认：只在服务器上改 Tag
	if (AActor* Owner = GetOwner())
	{
		if (!Owner->HasAuthority())
		{
			return;
		}
	}

	const FGameplayTag* TargetTag = TagMap.Find(InTag);
	if (!TargetTag || !TargetTag->IsValid())
	{
		return;
	}

	if (NewCount > 0)
	{
		TargetASC->AddLooseGameplayTag(*TargetTag);
	}
	else
	{
		TargetASC->RemoveLooseGameplayTag(*TargetTag);
	}
}


bool UTagRelayComponent::K2_UpdateVMM_LocomotionData()
{
	ACharacter* CharacterOwner = Cast<ACharacter>(GetOwner());
	if (!CharacterOwner)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] K2_UpdateVMM_LocomotionData: Owner is not a Character."));
		return false;
	}

	USkeletalMeshComponent* MeshComp = CharacterOwner->GetMesh();
	if (!MeshComp)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] K2_UpdateVMM_LocomotionData: Character has no Mesh."));
		return false;
	}

	UVMM_AnimInstance* VMMAnim = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!VMMAnim)
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("[TagRelay] K2_UpdateVMM_LocomotionData: AnimInstance is not UVMM_AnimInstance."));
		return false;
	}

	const bool bResult = VMMAnim->UpdateLocomotionData();
	NEON_UE_LOG(this, LogNeonVMM, Log, TEXT("[TagRelay] K2_UpdateVMM_LocomotionData: result = %s"), bResult ? TEXT("true") : TEXT("false"));
	return bResult;
}