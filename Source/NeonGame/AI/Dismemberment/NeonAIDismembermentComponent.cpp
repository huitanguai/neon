#include "NeonAIDismembermentComponent.h"

#include "AI/NeonAILog.h"
#include "NeonAIDismembermentCommon.h"
#include "NeonAIDismemberedAnimInstance.h"
#include "AI/Character/NeonAICharacter.h"

#include "TimerManager.h"
#include "SkeletalRenderPublic.h"
#include "Net/UnrealNetwork.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/RigidBodyIndexPair.h"
#include "PhysicsEngine/BodyInstance.h"
#include "BodyInstanceCore.h"
#include "Misc/AssertionMacros.h"
#include "BodySetupCore.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Tools/NeonLogSetting.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#endif

#define AllMeshes for(USkeletalMeshComponent* Mesh : GetAllMeshes()) if(Mesh) Mesh

//static FName NAME_LyraCharacterCollisionProfile_Mesh(TEXT("LyraPawnMesh"));

UNeonAIDismembermentComponent::UNeonAIDismembermentComponent()
{	PrimaryComponentTick.bCanEverTick = false;

	// Default Limb Collision Settings to old defaults for Backwards Compatibility
// 	FBodyInstance Body;
// 	Body.SetObjectType(ECC_PhysicsBody);
// 	Body.SetResponseToAllChannels(ECR_Ignore); 
// 	Body.SetResponseToChannel(ECC_WorldStatic, ECR_Block);
// 	Body.SetResponseToChannel(ECC_WorldDynamic, ECR_Block);
	//Body.SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Mesh);
	//LimbCollisionSettings = Body;

	if(GetOwner() && DismembermentMeshComponents.Num() < 1 && SourceMeshComponents.Num() < 1 && !bOverrideSourceMesh)
	{
		USkeletalMeshComponent* OwnerSourceMesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();

		if(OwnerSourceMesh)
		{
			SourceMeshComponents.Add(OwnerSourceMesh->GetName());
			DismembermentMeshComponents.Add(OwnerSourceMesh);
		}
	}
	IsInitReady = false;
}

// Called when the game starts
void UNeonAIDismembermentComponent::BeginPlay()
{
	Super::BeginPlay();

	SkeletalMeshComponent = Cast<USkeletalMeshComponent>(GetOwner()->GetComponentByClass(USkeletalMeshComponent::StaticClass()));

	if (!SkeletalMeshComponent && DismembermentMeshComponents.Num() < 1)
	{
		NEON_UE_LOG(this, LogNeonAIDismemberment, Error, TEXT("UNeonAIDismembermentComponent::BeginPlay | Cannot find the Owners Skeletal Mesh Component. Please make sure %s has a Skeletal Mesh Component."), *GetOwner()->GetName());
		return;
	}

// 	if (!DismemberedAnimInstance)
// 	{
// 		NEON_UE_LOG(this, LogNeonAIDismemberment, Error, TEXT("UNeonAIDismembermentComponent::BeginPlay | The Component of %s cannot find the DismemberedAnimInstance."), *GetOwner()->GetName());
// 		return;
// 	}
	
	UpdateLimbMap();

	if (!LimbMap)
	{
		NEON_UE_LOG(this, LogNeonAIDismemberment, Error, TEXT("UNeonAIDismembermentComponent::BeginPlay | The LimbMap of %s is null."), *GetOwner()->GetName());
		return;
	}

	IsInitReady = true;
}

void UNeonAIDismembermentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	for (ANeonAIDismembermentBase* AIDismemberment : SpawnedBodyParts)
	{
		if (AIDismemberment )
		{
			AIDismemberment->Destroy();
		}
	}

}

void UNeonAIDismembermentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//DOREPLIFETIME(UNeonAIDismembermentComponent, DismemberedBones);
}

USkeletalMesh* UNeonAIDismembermentComponent::GetMesh() const
{
	return GetSkeletalMeshComponent()->GetSkeletalMeshAsset();
}

USkeletalMeshComponent* UNeonAIDismembermentComponent::GetSkeletalMeshComponent() const
{
	if(bOverrideSourceMesh && DismembermentMeshComponents.IsValidIndex(0)) 
		return DismembermentMeshComponents[0];

	return SkeletalMeshComponent;
}

TArray<FString> UNeonAIDismembermentComponent::GetSkeletalMeshOptions() const
{
	if(!GetOwner()) 
	{
		return {};
	}

	TArray<USkeletalMeshComponent*> OwnerComponents;
	GetOwner()->GetComponents(OwnerComponents);

	TArray<FString> Options;
	for (USkeletalMeshComponent* Component : OwnerComponents)
	{
		Options.Add(Component->GetName());
	}

	return Options;
}

TArray<USkeletalMeshComponent*> UNeonAIDismembermentComponent::GetAllAttachedMeshes() const
{
	TArray<USceneComponent*> Children;
	GetSkeletalMeshComponent()->GetChildrenComponents(true, Children);
	
	TArray<USkeletalMeshComponent*> ChildMeshes;

	for (USceneComponent* Child : Children)
	{
		if(!Child->IsA(USkeletalMeshComponent::StaticClass())) 
			continue;

		if(Child->ComponentTags.Contains("Dismembered Limb")) 
			continue;
	
		USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Child);
		if(Mesh) 
			ChildMeshes.Add(Mesh);
	}

	ChildMeshes.RemoveSwap(GetSkeletalMeshComponent());

	return ChildMeshes;
}

TArray<USkeletalMeshComponent*> UNeonAIDismembermentComponent::GetAllAttachedMeshes(USkeletalMeshComponent* Component) const
{
	TArray<USceneComponent*> Children;
	Component->GetChildrenComponents(true, Children);

	TArray<USkeletalMeshComponent*> ChildMeshes;

	for (USceneComponent* Child : Children)
	{
		if(!Child->IsA(USkeletalMeshComponent::StaticClass())) 
			continue;
	
		USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Child);
		if(Mesh) 
			ChildMeshes.Add(Mesh);
	}

	return ChildMeshes;
}

TArray<USkeletalMeshComponent*> UNeonAIDismembermentComponent::GetAllAttachedMeshes(const FName& LimbName) const
{
	TArray<USceneComponent*> Children;
	SkeletalMeshComponent->GetChildrenComponents(true, Children);

	TArray<USkeletalMeshComponent*> ChildMeshes;

	for (USceneComponent* Child : Children)
	{
		if(!Child->IsA(USkeletalMeshComponent::StaticClass())) 
			continue;
		// If Attached to a Socket then make sure the socket exist on the limb
		if(Child->GetAttachSocketName() == NAME_None && !LimbMap->GetLimb(LimbName).Get().Contains(Child->GetAttachSocketName()))
			continue;
		
		USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Child);
		if(Mesh) 
			ChildMeshes.Add(Mesh);
	}

	return ChildMeshes;
}

TArray<USkeletalMeshComponent*> UNeonAIDismembermentComponent::GetAllMeshes() const
{
	if(bOverrideSourceMesh && DismembermentMeshComponents.Num() > 0) 
		return DismembermentMeshComponents;
	
	if(!bSupportAttachedChildMeshes) 
		return {GetSkeletalMeshComponent()};
	
	TArray<USkeletalMeshComponent*> Meshes = GetAllAttachedMeshes();

	if(Meshes.Num() < 1) 
		return {GetSkeletalMeshComponent()};

	Meshes.Insert(GetSkeletalMeshComponent(), 0);

	return Meshes;
}

void UNeonAIDismembermentComponent::InitVertexColors()
{
	TArray<FLinearColor> Colors;
	Colors.Init(FLinearColor(0,0,0,1), GetVertexNum(GetSkeletalMeshComponent()));
	GetSkeletalMeshComponent()->SetVertexColorOverride_LinearColor(0, Colors);
}

bool UNeonAIDismembermentComponent::IsLimbMapOutdated() const
{
	if(!LimbMap) 
		return true;
	return LimbMap->Mesh != GetSkeletalMeshComponent()->GetSkeletalMeshAsset();
}

void UNeonAIDismembermentComponent::UpdateLimbMap()
{
	if(!GetSkeletalMeshComponent()->GetSkeletalMeshAsset())
	{
		NEON_UE_LOG(this, LogNeonAIDismemberment, Error, TEXT("Skeletal Mesh of %s is Invalid"), *GetOwner()->GetName());
		LimbMap = nullptr;
		return;
	}

	LimbMap = CreateLimbMap();
	DismemberedVertices.SetNumZeroed(LimbMap->VertexNum);
}

ULimbMap* UNeonAIDismembermentComponent::CreateLimbMap()
{
	ULimbMap* NewMap = NewObject<ULimbMap>(this, ULimbMap::StaticClass(), NAME_None, RF_Transient);

	NewMap->Mesh = GetMesh();
	NewMap->Initialize();

	return NewMap;
}

void UNeonAIDismembermentComponent::UpdateMissingLimbs(USkeletalMeshComponent* InDismemberedLimb, const FName& BoneName)
{
	// Add the Limb to the Missing Limbs map at the end of everything else
	FLimb& Limb = LimbMap->GetLimb(BoneName);
	
	for(FName Bone : Limb.Get())
	{
		// This could have issues with overriding child limbs that are dismembered.
		MissingLimbs.Add(Bone, InDismemberedLimb);
	}
}

// void UNeonAIDismembermentComponent::OnRep_DismemberedBones()
// {
// 	FTimerHandle Handle;
// 	GetWorld()->GetTimerManager().SetTimer(Handle, this, &UNeonAIDismembermentComponent::DismemberPingDelayed, 1.f, false);
// }

// void UNeonAIDismembermentComponent::DismemberPingDelayed()
// {
// 	for (const FName Bone : GetNetDeltaDismemberedBones())
// 	{
// 		DismemberLimb_Internal(Bone, FVector(0));
// 	}
// }

// TArray<FName> UNeonAIDismembermentComponent::GetNetDeltaDismemberedBones()
// {
// 	TArray<FName> Out;
// 	
// 	for (FName Bone : DismemberedBones)
// 	{
// 		if(!NetDeltaDismemberedBones.Contains(Bone)) 
// 			Out.Add(Bone);
// 	}
// 
// 	return Out;
// }

TArray<FString> UNeonAIDismembermentComponent::GetBoneNameOptions() const
{
	TArray<USkeletalMeshComponent*> SourceMeshComps;
	
	if(bOverrideSourceMesh)
	{
		SourceMeshComps = DismembermentMeshComponents;
	}
	else
	{
		if(!GetOwner()) 
			return {};
		GetOwner()->GetComponents(SourceMeshComps);
	}

	TArray<FString> Out;
	for (USkeletalMeshComponent* SourceMeshComp : SourceMeshComps)
	{
		TArray<FName> BoneNames;
		SourceMeshComp->GetBoneNames(BoneNames);

		for (FName BoneName : BoneNames) 
			Out.Add(BoneName.ToString());
	}

	return Out;
}

// bool UNeonAIDismembermentComponent::CheckBoneFilter(const FName BoneName) const
// {
// 	if(ExcludedBones.Contains(BoneName)) 
// 		return false;
// 	if(WhitelistBones.Num() > 0 && !WhitelistBones.Contains(BoneName)) 
// 		return false;
// 
// 	return true;
// }

int32 UNeonAIDismembermentComponent::GetVertexNum(const int32 LOD) const
{
	return GetVertexNum(GetSkeletalMeshComponent(), LOD);
}

int32 UNeonAIDismembermentComponent::GetVertexNum(const USkeletalMeshComponent* InMesh, const int32 LOD) const
{
	return InMesh->GetSkeletalMeshRenderData()->LODRenderData[LOD].GetNumVertices();
}

//void UNeonAIDismembermentComponent::DismemberLimb(const FName& BoneName, const FVector Impulse)
//{
	//CreateDismembermentLimbTarget(BoneName, Impulse);

	/*
	DismemberLimb_Internal(BoneName, Impulse);

	if(!GetIsReplicated()) 
		return;
	if(GetOwner()->HasAuthority())
	{
		DismemberLimb_Multi(BoneName, Impulse);
	}
	else
	{
		DismemberLimb_Server(BoneName, Impulse);
	}
	*/
//}

// void UNeonAIDismembermentComponent::DismemberLimb_Server_Implementation(const FName BoneName, const FVector& Impulse)
// {
// 	DismemberLimb_Internal(BoneName, Impulse);
// 
// 	DismemberLimb_Multi(BoneName, Impulse);
// }
// 
// bool UNeonAIDismembermentComponent::DismemberLimb_Server_Validate(FName BoneName, const FVector& Impulse)
// {
// 	return true;
// }
// 
// void UNeonAIDismembermentComponent::DismemberLimb_Multi_Implementation(const FName BoneName, const FVector& Impulse)
// {
// 	if(GetOwner()->HasAuthority()) 
// 		return;
// 
// 	DismemberLimb_Internal(BoneName, Impulse);
// }
// 
// bool UNeonAIDismembermentComponent::DismemberLimb_Multi_Validate(FName BoneName, const FVector& Impulse)
// {
// 	return true;
// }

// void UNeonAIDismembermentComponent::DismemberLimb_Internal(FName BoneName, const FVector& Impulse)
// {
// 	if(bDisableDismemberment) 
// 		return;
// 
// 	if(RemappedBones.Contains(BoneName)) 
// 		BoneName = *RemappedBones.Find(BoneName);
// 
// 	if(!CheckBoneFilter(BoneName)) 
// 		return;
// 
// 	if(MissingLimbs.Contains(BoneName)) 
// 		return;
// 
// 	if(IsLimbMapOutdated()) 
// 		UpdateLimbMap();
// 
// 	PreDismemberment(BoneName, Impulse);
// 
// 	// Hide the Limb of there Characters Mesh
// 	AllMeshes->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
// 
// 	/* Break Constraint so that the limbs physics are not being simulated, This can cause weird things like getting an arm caught on something even tho the arm does not exist. */
// 	AllMeshes->BreakConstraint(FVector(0),FVector(0), BoneName);
// 
// 	/* Create the New Skeletal Mesh Component for the Dismembered Mesh */
// 	USkeletalMeshComponent* DismemberedLimb = CreateDismemberedLimb(BoneName);
// 
// 	/* Set the Anim Instance so that the bones will update */
// 	SetDismemberedAnimInstance(DismemberedLimb, BoneName);
// 
// 	/* Removes any limbs that have already been dismembered */
// 	RemovePreviouslyDismemberedLimbs(DismemberedLimb);
// 
// 	BeginFrameDelayedDismemberment(DismemberedLimb, BoneName, Impulse);
// 
// 	DismemberedBones.Add(BoneName);
// 	NetDeltaDismemberedBones.Add(BoneName);
// }

void UNeonAIDismembermentComponent::DismemberLimbFrameDelayed()
{
	for(FDismemberedLimbFrameDelay& Data : FrameDelayedDismemberedLimbs)
	{
		USkeletalMeshComponent* CachedDismemberedLimb = Data.SkeletalMeshComponent;
		CreateDismemberPhysicsAsset(CachedDismemberedLimb, Data.BoneName);

		//CachedDismemberedLimb->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	
		//CachedDismemberedLimb->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		//CachedDismemberedLimb->SetCollisionObjectType(ECC_PhysicsBody);
		//CachedDismemberedLimb->SetCollisionResponseToAllChannels(ECR_Ignore);
		//CachedDismemberedLimb->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		//CachedDismemberedLimb->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);

		//CreateDismemberPhysicsAsset(CachedDismemberedLimb, Data.BoneName);
		
		//CachedDismemberedLimb->SetSimulatePhysics(true);
		
		//CachedDismemberedLimb->AddImpulse(Data.Impulse, Data.BoneName, true);
		
		UpdateMissingLimbs(CachedDismemberedLimb, Data.BoneName);
		PostDismemberment(Data.BoneName, CachedDismemberedLimb);
	}

	FrameDelayedDismemberedLimbs.Reset();
}

// void UNeonAIDismembermentComponent::SetDismemberedAnimInstance(USkeletalMeshComponent* Component, FName BoneName) const
// {
// 	Component->SetAnimInstanceClass(DismemberedAnimInstance);
// 
// 	UNeonAIDismemberedAnimInstance* AnimInstance = Cast<UNeonAIDismemberedAnimInstance>(Component->GetAnimInstance());
// 	if(AnimInstance) 
// 		AnimInstance->Limb = BoneName;
// }

void UNeonAIDismembermentComponent::RemovePreviouslyDismemberedLimbs(USkeletalMeshComponent* Component)
{
	/* Hides already dismembered limbs. For Example, Dismembering a Hand then the Arm. The New Arm should not have the previously removed hand. */
	for(TTuple<FName, USkeletalMeshComponent*> Child : MissingLimbs)
	{
		Component->HideBoneByName(Child.Key, EPhysBodyOp::PBO_Term);
	}
}

void UNeonAIDismembermentComponent::CreateDismemberPhysicsAsset(USkeletalMeshComponent* Component, const FName& InLimb) const
{
	UPhysicsAsset* NewPhysicsAsset = DuplicateObject<UPhysicsAsset>(Component->GetPhysicsAsset(), Component);
	
	TArray<FName> BoneNames;
	Component->GetBoneNames(BoneNames);
	for(const FName Bone : BoneNames)
	{
		int32 Index = NewPhysicsAsset->FindBodyIndex(Bone);
	
		if(Index == INDEX_NONE) 
			continue;
		if(LimbMap->GetLimb(InLimb).Get().Contains(Bone)) 
			continue;

		TerminatePhysicsBodies(NewPhysicsAsset, Index); // <--- From: FPhysicsAssetUtils::DestroyBody(NewPhysicsAsset, Index);
	}
	
	Component->SetPhysicsAsset(NewPhysicsAsset, true);
}

void UNeonAIDismembermentComponent::TerminatePhysicsBodies(UPhysicsAsset* PhysicsAsset, int32 Index) const
{
	if(!PhysicsAsset)
		return;
	// First we must correct the CollisionDisableTable.
	// All elements which refer to bodyIndex are removed.
	// All elements which refer to a body with index >bodyIndex are adjusted. 

	TMap<FRigidBodyIndexPair,bool> NewCDT;
	for(int32 i=1; i< PhysicsAsset->SkeletalBodySetups.Num(); i++)
	{
		for(int32 j=0; j<i; j++)
		{
			FRigidBodyIndexPair Key(j,i);

			// If there was an entry for this pair, and it doesn't refer to the removed body, we need to add it to the new CDT.
			if( PhysicsAsset->CollisionDisableTable.Find(Key) )
			{
				if(i != Index && j != Index)
				{
					int32 NewI = (i > Index) ? i-1 : i;
					int32 NewJ = (j > Index) ? j-1 : j;

					FRigidBodyIndexPair NewKey(NewJ, NewI);
					NewCDT.Add(NewKey, 0);
				}
			}
		}
	}

	PhysicsAsset->CollisionDisableTable = NewCDT;

	// Now remove any constraints that were attached to this body.
	// This is a bit yuck and slow...
	TArray<int32> Constraints;
	PhysicsAsset->BodyFindConstraints(Index, Constraints);

	while(Constraints.Num() > 0)
	{
		PhysicsAsset->ConstraintSetup.RemoveAt(Constraints[0]);
		PhysicsAsset->BodyFindConstraints(Index, Constraints);
	}

	// Remove pointer from array. Actual objects will be garbage collected.
	PhysicsAsset->SkeletalBodySetups.RemoveAt(Index);

	PhysicsAsset->UpdateBodySetupIndexMap();
	// Update body indices.
	PhysicsAsset->UpdateBoundsBodiesArray();
}

FBodyInstance* UNeonAIDismembermentComponent::GetBodyInstance(USkeletalMeshComponent* Component, const FName& BoneName)
{
	for(int32 i = 0; i < Component->Bodies.Num(); i++)
	{
		FBodyInstance* Body = Component->Bodies[i];
	
		if(BoneName == Body->BodySetup->BoneName) 
			return Body;
	}

	return nullptr;
}

// USkeletalMeshComponent* UNeonAIDismembermentComponent::CreateDismemberedLimb(const FName& BoneName)
// {
// 	USkeletalMeshComponent* DisLimb = NewObject<USkeletalMeshComponent>(GetOwner());
// 
// 	DisLimb->ComponentTags.Add("Dismembered Limb");
// 	
// 	DisLimb->AttachToComponent(GetSkeletalMeshComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale, BoneName);
// 	
// 	DisLimb->RegisterComponent();
// 
// 	// Copy Mesh
// 	DisLimb->SetSkeletalMesh(GetSkeletalMeshComponent()->GetSkeletalMeshAsset());
// 	
// 	// Copy Materials
// 	for(int32 i = 0; i < GetSkeletalMeshComponent()->GetNumMaterials(); i++)
// 	{
// 		DisLimb->SetMaterial(i, GetSkeletalMeshComponent()->GetMaterial(i));
// 	}
// 
// 	DisLimb->bReceivesDecals = GetSkeletalMeshComponent()->bReceivesDecals;
// 	
// 	// Copy Physics Asset
// 	DisLimb->SetPhysicsAsset(GetSkeletalMeshComponent()->GetPhysicsAsset());
// 
// 	// Set Collision Data
// 	//DisLimb->SetCollisionObjectType(LimbCollisionSettings.GetObjectType());
// 	//DisLimb->SetCollisionEnabled(LimbCollisionSettings.GetCollisionEnabled());
// 	//DisLimb->SetCollisionResponseToChannels(LimbCollisionSettings.GetResponseToChannels());
// 	//DisLimb->SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Mesh);
// 
// 	DisLimb->SetCanEverAffectNavigation(CanEverAffectNavigation());
// 
// 	CopyVertexColorsToMesh(GetSkeletalMeshComponent(), DisLimb);
// 
// 	if(bSupportAttachedChildMeshes)
// 	{
// 		// Create Mesh for every Attached Mesh
// 		for (USkeletalMeshComponent* Mesh : GetAllAttachedMeshes())
// 		{
// 			if(Mesh->ComponentTags.Contains("No Dismemberment")) 
// 				continue;
// 			// If its a mesh that has an attached socket, then make sure the meshes socket is attached to this limb
// 			if(Mesh->GetAttachSocketName() != NAME_None && !LimbMap->GetLimb(BoneName).Get().Contains(Mesh->GetAttachSocketName())) 
// 				continue;
// 
// 			// If Mesh is meant to be transferred, then dont create a new mesh. (Ex. Guns, Swords, etc.)
// 			if(Mesh->ComponentTags.Contains("Transfer Dismemberment"))
// 			{
// 				Mesh->AttachToComponent(DisLimb, FAttachmentTransformRules::SnapToTargetIncludingScale, Mesh->GetAttachSocketName());
// 				continue;
// 			}
// 		
// 			// Copy the Mesh so that we can remove its limbs. Else, Its an attached item such as a gun or sword.
// 			USkeletalMeshComponent* Child = NewObject<USkeletalMeshComponent>(GetOwner());
// 
// 			Child->ComponentTags.Add("Dismembered Limb");
// 		
// 			Child->AttachToComponent(DisLimb, FAttachmentTransformRules::SnapToTargetIncludingScale, Mesh->GetAttachSocketName());
// 
// 			// Dont Initialize a Mesh that is being transferred
// 			Child->RegisterComponent();
// 		
// 			// Copy Mesh
// 			Child->SetSkeletalMesh(Mesh->GetSkeletalMeshAsset());
// 
// 			// Copy Materials
// 			for(int32 i = 0; i < Mesh->GetNumMaterials(); i++)
// 			{
// 				Child->SetMaterial(i, Mesh->GetMaterial(i));
// 			}
// 
// 			Child->bReceivesDecals = Mesh->bReceivesDecals;
// 
// 			Child->SetLeaderPoseComponent(DisLimb);
// 
// 			CopyVertexColorsToMesh(Mesh, Child);
// 		}
// 	}
// 
// 	return DisLimb;
// }

void UNeonAIDismembermentComponent::DestroyLimb(const FName& BoneName)
{
	/* Scales the Bone and its child bones down to 0 */
	if(bSupportAttachedChildMeshes)
	{
		AllMeshes->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
	}
	else
	{
		GetSkeletalMeshComponent()->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
	}
}

void UNeonAIDismembermentComponent::BeginFrameDelayedDismemberment(USkeletalMeshComponent* Component, const FName& BoneName, const FVector& Impulse)
{
	FDismemberedLimbFrameDelay Data;
	Data.SkeletalMeshComponent = Component;
	Data.BoneName = BoneName;
	Data.Impulse = Impulse;

	FrameDelayedDismemberedLimbs.Add(Data);
	
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UNeonAIDismembermentComponent::DismemberLimbFrameDelayed);
}

void UNeonAIDismembermentComponent::GetDismemberAlphas(const FName& BoneName, TArray<FLinearColor>& Colors, TArray<FLinearColor>& Inverted)
{
	TArray<float> VertexAlpha = LimbMap->GetMaskOfImmediateLimb(BoneName, 0.1f, false);
	
	Colors.SetNumUninitialized(VertexAlpha.Num());
	Inverted.SetNumUninitialized(VertexAlpha.Num());

	for(int32 i = 0; i < VertexAlpha.Num(); i++)
	{
		FLinearColor Color = GetSkeletalMeshComponent()->GetVertexColor(i);
		Color.A = VertexAlpha[i];

		Colors[i] = Color;
		
		Color.A = (1 - Color.A) - DismemberedVertices[i].A;
		Inverted[i] = Color;
	}
}

TArray<float> UNeonAIDismembermentComponent::CombineDismemberVertices(const TArray<float>& V1, const TArray<float>& V2)
{
	TArray<float> Out;

	for(int32 i = 0; i < V1.Num(); i++)
	{
		Out[i] = V1[i] > 0 ? V1[i] : V2[i];
	}

	return Out;
}

TArray<FLinearColor> UNeonAIDismembermentComponent::CombineDismemberVertices(const TArray<FLinearColor>& V1, const TArray<FLinearColor>& V2, const EDismemberColorChannel Channel)
{
	TArray<FLinearColor> Out;
	Out.SetNumZeroed(V1.Num());

	for(int32 i = 0; i < V1.Num(); i++)
	{
		Out[i] = GetColorOfChannel(V1[i], Channel) > 0 ? V1[i] : V2[i];
	}

	return Out;
}

FLinearColor UNeonAIDismembermentComponent::GetCurrentVertexColor(const USkeletalMeshComponent* Mesh, const int32 VertexIndex, const int32 LOD) const
{
	// Fail if no mesh or no color vertex buffer.
	FColor FallbackColor = FColor(255, 255, 255, 255);
	if (!Mesh->GetSkeletalMeshAsset() || !Mesh->MeshObject)
	{
		return FallbackColor.ReinterpretAsLinear();
	}

	// If there is an override, return that
	if (Mesh->LODInfo.Num() > 0 &&
		Mesh->LODInfo.IsValidIndex(LOD) &&
		Mesh->LODInfo[LOD].OverrideVertexColors != nullptr && 
		Mesh->LODInfo[LOD].OverrideVertexColors->IsInitialized() &&
		VertexIndex < (int32)Mesh->LODInfo[LOD].OverrideVertexColors->GetNumVertices() )
	{
		return Mesh->LODInfo[LOD].OverrideVertexColors->VertexColor(VertexIndex).ReinterpretAsLinear();
	}

	FSkeletalMeshLODRenderData& LODData = Mesh->MeshObject->GetSkeletalMeshRenderData().LODRenderData[LOD];
	
	if (!LODData.StaticVertexBuffers.ColorVertexBuffer.IsInitialized())
	{
		return FallbackColor.ReinterpretAsLinear();
	}

	// Find the chunk and vertex within that chunk, and skinning type, for this vertex.
	int32 SectionIndex;
	int32 VertIndex;
	LODData.GetSectionFromVertexIndex(VertexIndex, SectionIndex, VertIndex);

	check(SectionIndex < LODData.RenderSections.Num());
	const FSkelMeshRenderSection& Section = LODData.RenderSections[SectionIndex];
	
	int32 VertexBase = Section.BaseVertexIndex;

	return LODData.StaticVertexBuffers.ColorVertexBuffer.VertexColor(VertexBase + VertIndex).ReinterpretAsLinear();
}

TArray<FLinearColor> UNeonAIDismembermentComponent::GetCurrentVertexColors(const USkeletalMeshComponent* Mesh)
{
	return GetCurrentVertexColors(Mesh, 0);
}

TArray<FLinearColor> UNeonAIDismembermentComponent::FColorArrayToLinear(const TArray<FColor>& Colors) const
{
	TArray<FLinearColor> LinearColors;
	LinearColors.SetNum(Colors.Num());

	for (int32 i = 0; i < Colors.Num(); ++i)
	{
		LinearColors[i] = Colors[i].ReinterpretAsLinear();
	}
	
	return LinearColors;
}

float UNeonAIDismembermentComponent::GetColorOfChannel(const FLinearColor& Color, const EDismemberColorChannel Channel)
{
	switch (Channel)
	{
	case EDismemberColorChannel::R_Channel:
		{
			return Color.R;
		}
	case EDismemberColorChannel::G_Channel:
		{
			return Color.G;
		}
	case EDismemberColorChannel::B_Channel:
		{
			return Color.B;
		}
	case EDismemberColorChannel::A_Channel:
		{
			return Color.A;
		}
	}

	return 0;
}

void UNeonAIDismembermentComponent::SetColorOfChannel(FLinearColor& Color, const float Value, const EDismemberColorChannel Channel)
{
	switch (Channel)
	{
	case EDismemberColorChannel::R_Channel:
		{
			Color.R = Value;
			return;
		}
	case EDismemberColorChannel::G_Channel:
		{
			Color.G = Value;
			return;
		}
	case EDismemberColorChannel::B_Channel:
		{
			Color.B = Value;
			return;
		}
	case EDismemberColorChannel::A_Channel:
		{
			Color.A = Value;
			return;
		}
	}
}

void UNeonAIDismembermentComponent::AddColorOfChannel(FLinearColor& Color, float Value, EDismemberColorChannel Channel)
{
	switch (Channel)
	{
	case EDismemberColorChannel::R_Channel:
		{
			Color.R += Value;
			return;
		}
	case EDismemberColorChannel::G_Channel:
		{
			Color.G += Value;
			return;
		}
	case EDismemberColorChannel::B_Channel:
		{
			Color.B += Value;
			return;
		}
	case EDismemberColorChannel::A_Channel:
		{
			Color.A += Value;
			return;
		}
	}
}

void UNeonAIDismembermentComponent::MaxColorOfChannel(FLinearColor& Color, float Value, EDismemberColorChannel Channel)
{
	switch (Channel)
	{
	case EDismemberColorChannel::R_Channel:
		{
			Color.R = FMath::Max(Color.R, Value);
			return;
		}
	case EDismemberColorChannel::G_Channel:
		{
			Color.G = FMath::Max(Color.G, Value);
			return;
		}
	case EDismemberColorChannel::B_Channel:
		{
			Color.B = FMath::Max(Color.B, Value);
			return;
		}
	case EDismemberColorChannel::A_Channel:
		{
			Color.A = FMath::Max(Color.A, Value);
			return;
		}
	}
}

void UNeonAIDismembermentComponent::MinColorOfChannel(FLinearColor& Color, float Value, EDismemberColorChannel Channel)
{
	switch (Channel)
	{
	case EDismemberColorChannel::R_Channel:
		{
			Color.R = FMath::Min(Color.R, Value);
			return;
		}
	case EDismemberColorChannel::G_Channel:
		{
			Color.G = FMath::Min(Color.G, Value);
			return;
		}
	case EDismemberColorChannel::B_Channel:
		{
			Color.B = FMath::Min(Color.B, Value);
			return;
		}
	case EDismemberColorChannel::A_Channel:
		{
			Color.A = FMath::Min(Color.A, Value);
			return;
		}
	}
}

void UNeonAIDismembermentComponent::InvertLinearColorAlpha(TArray<FLinearColor>& Colors)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		Colors[i].A = 1 - Colors[i].A;
	}
}

void UNeonAIDismembermentComponent::SetLinearColorChannel(TArray<FLinearColor>& Colors, TArray<float>& Values, EDismemberColorChannel Channel)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		SetColorOfChannel(Colors[i], Values[i], Channel);
	}
}

void UNeonAIDismembermentComponent::SetLinearColorChannel(TArray<FLinearColor>& Colors, const float Value, const EDismemberColorChannel Channel)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		SetColorOfChannel(Colors[i], Value, Channel);
	}
}

void UNeonAIDismembermentComponent::AddLinearColorChannel(TArray<FLinearColor>& Colors, TArray<float>& Values, const EDismemberColorChannel Channel)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		AddColorOfChannel(Colors[i], Values[i], Channel);
	}
}

void UNeonAIDismembermentComponent::MaxLinearColorChannel(TArray<FLinearColor>& Colors, TArray<float>& Values, const EDismemberColorChannel Channel)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		MaxColorOfChannel(Colors[i], Values[i], Channel);
	}
}

void UNeonAIDismembermentComponent::MinLinearColorChannel(TArray<FLinearColor>& Colors, TArray<float>& Values, const EDismemberColorChannel Channel)
{
	for(int32 i = 0; i < Colors.Num(); i++)
	{
		MinColorOfChannel(Colors[i], Values[i], Channel);
	}
}

void UNeonAIDismembermentComponent::InvertArrayValues(TArray<float>& Values)
{
	for(int32 i = 0; i < Values.Num(); i++)
	{
		Values[i] = 1 - Values[i];
	}
}

void UNeonAIDismembermentComponent::ApplyMaskedVertexColors(const TArray<FLinearColor>& VertexColors) const
{
	GetSkeletalMeshComponent()->SetVertexColorOverride_LinearColor(0, VertexColors);
}

TArray<FLinearColor> UNeonAIDismembermentComponent::GetCurrentVertexColors(const int32 LODIndex)
{
	return GetCurrentVertexColors(GetSkeletalMeshComponent(), LODIndex);
}

TArray<FLinearColor> UNeonAIDismembermentComponent::GetCurrentVertexColors(const USkeletalMeshComponent* Mesh, const int32 LODIndex) const
{
	TArray<FLinearColor> Out;
	Out.SetNumUninitialized(GetVertexNum(Mesh, LODIndex));

	for(int32 i = 0; i < GetVertexNum(Mesh, LODIndex); i++)
	{
		Out[i] = GetCurrentVertexColor(Mesh, i, LODIndex);
	}

	return Out;
}

void UNeonAIDismembermentComponent::CopyVertexColorsToMesh(const USkeletalMeshComponent* FromMesh, USkeletalMeshComponent* ToMesh)
{
	if(!FromMesh || !ToMesh || !FromMesh->GetSkeletalMeshRenderData()) 
		return;
	
	int32 NumLODs = FromMesh->GetSkeletalMeshRenderData()->LODRenderData.Num();
	
	for (int32 LOD = 0; LOD < NumLODs; ++LOD)
	{
		TArray<FLinearColor> Colors = GetCurrentVertexColors(FromMesh, LOD);
		ToMesh->SetVertexColorOverride_LinearColor(LOD, Colors);
	}
}

void UNeonAIDismembermentComponent::PreDismemberment(const FName& BoneName, const FVector& Impulse)
{
	OnPreDismemberment.Broadcast(BoneName, Impulse);
}

void UNeonAIDismembermentComponent::PostDismemberment(const FName& BoneName, USkeletalMeshComponent* DismemberMesh)
{
	OnPostDismemberment.Broadcast(BoneName, DismemberMesh);
}

#if WITH_EDITOR
void UNeonAIDismembermentComponent::SetAnimInstanceTargetSkeleton(UObject* InAnimInstance, USkeleton* InSkeleton)
{
	UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(InAnimInstance);

	if(!Blueprint) 
		return;

	Blueprint->Modify();
	Blueprint->TargetSkeleton = InSkeleton;
}

void UNeonAIDismembermentComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if(PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ThisClass, SourceMeshComponents))
	{
		if(!GetOwner()) 
			return;
		
		DismembermentMeshComponents.Empty();
		
		TArray<USkeletalMeshComponent*> MeshComponents;
		GetOwner()->GetComponents(MeshComponents);

		for (USkeletalMeshComponent* MeshComponent : MeshComponents)
		{
			if(SourceMeshComponents.Contains(MeshComponent->GetName())) DismembermentMeshComponents.Add(MeshComponent);
		}
	}
}
#endif

void UNeonAIDismembermentComponent::CopyMeshData(const USkeletalMeshComponent* FromMesh, USkeletalMeshComponent* ToMesh)
{
	if (FromMesh && ToMesh)
	{
		// Copy Mesh
		// ToMesh->SetSkeletalMesh(FromMesh->GetSkeletalMeshAsset());

		// Copy Materials
		for (int32 i = 0; i < FromMesh->GetNumMaterials(); i++)
		{
			ToMesh->SetMaterial(i, FromMesh->GetMaterial(i));
		}

		ToMesh->bReceivesDecals = FromMesh->bReceivesDecals;

		// Copy Physics Asset
		// ToMesh->SetPhysicsAsset(FromMesh->GetPhysicsAsset());

		CopyVertexColorsToMesh(FromMesh, ToMesh);
	}
}

void UNeonAIDismembermentComponent::CopyAttachedChildMeshes(const FName& BoneName, USkeletalMeshComponent* ToMesh)
{
	if (bSupportAttachedChildMeshes)
	{
		// Create Mesh for every Attached Mesh
		for (USkeletalMeshComponent* Mesh : GetAllAttachedMeshes())
		{
			if (Mesh->ComponentTags.Contains("No Dismemberment"))
				continue;
			// If its a mesh that has an attached socket, then make sure the meshes socket is attached to this limb
			if (Mesh->GetAttachSocketName() != NAME_None && !LimbMap->GetLimb(BoneName).Get().Contains(Mesh->GetAttachSocketName()))
				continue;

			// If Mesh is meant to be transferred, then dont create a new mesh. (Ex. Guns, Swords, etc.)
			if (Mesh->ComponentTags.Contains("Transfer Dismemberment"))
			{
				Mesh->AttachToComponent(ToMesh, FAttachmentTransformRules::SnapToTargetIncludingScale, Mesh->GetAttachSocketName());
				continue;
			}

			// Copy the Mesh so that we can remove its limbs. Else, Its an attached item such as a gun or sword.
			USkeletalMeshComponent* Child = NewObject<USkeletalMeshComponent>(GetOwner());

			Child->ComponentTags.Add("Dismembered Limb");

			Child->AttachToComponent(ToMesh, FAttachmentTransformRules::SnapToTargetIncludingScale, Mesh->GetAttachSocketName());

			// Dont Initialize a Mesh that is being transferred
			Child->RegisterComponent();

			// Copy Mesh
			Child->SetSkeletalMesh(Mesh->GetSkeletalMeshAsset());

			// Copy Materials
			for (int32 i = 0; i < Mesh->GetNumMaterials(); i++)
			{
				Child->SetMaterial(i, Mesh->GetMaterial(i));
			}

			Child->bReceivesDecals = Mesh->bReceivesDecals;

			Child->SetLeaderPoseComponent(ToMesh);

			CopyVertexColorsToMesh(Mesh, Child);
		}
	}
}

void UNeonAIDismembermentComponent::ServerDismemberLimb(const FName& BoneName, const FVector& Impulse)
{
	if (bDisableDismemberment)
		return;

	if (MissingLimbs.Contains(BoneName))
		return;

	UWorld* World = GetWorld();
	if(!World)
		return;

	if (IsLimbMapOutdated())
		UpdateLimbMap();

	PreDismemberment(BoneName, Impulse);

	// Hide the Limb of there Characters Mesh
	AllMeshes->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);

	/* Break Constraint so that the limbs physics are not being simulated, This can cause weird things like getting an arm caught on something even tho the arm does not exist. */
	AllMeshes->BreakConstraint(FVector(0), FVector(0), BoneName);

	FTransform SocketTransf = GetSkeletalMeshComponent()->GetSocketTransform(BoneName);
	SocketTransf.SetScale3D(FVector(1.0f, 1.0f, 1.0f));
	ANeonAIDismembermentBase* DismembermentTarget = World->SpawnActorDeferred<ANeonAIDismembermentBase>(DismemberLimbClass.Get(), SocketTransf, NULL, NULL, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (DismembermentTarget)
	{
		DismembermentTarget->DismembermentRepData.DismembermentBoneName = BoneName;
		DismembermentTarget->DismembermentRepData.Owner = Cast<ANeonAICharacter>(GetOwner());
		DismembermentTarget->DismembermentRepData.Impulse = Impulse;

		USkeletalMeshComponent* DisLimbSkeletalMesh = Cast<USkeletalMeshComponent>(DismembermentTarget->GetComponentByClass(USkeletalMeshComponent::StaticClass()));
		if (DisLimbSkeletalMesh)
		{
			DisLimbSkeletalMesh->ComponentTags.Add("Dismembered Limb");
			UNeonAIDismemberedAnimInstance* AnimInstance = Cast<UNeonAIDismemberedAnimInstance>(DisLimbSkeletalMesh->GetAnimInstance());
			if (AnimInstance)
				AnimInstance->Limb = BoneName;

			CopyMeshData(GetSkeletalMeshComponent(), DisLimbSkeletalMesh);
			CopyAttachedChildMeshes(BoneName, DisLimbSkeletalMesh);

			/* Removes any limbs that have already been dismembered */
			RemovePreviouslyDismemberedLimbs(DisLimbSkeletalMesh);
			BeginFrameDelayedDismemberment(DisLimbSkeletalMesh, BoneName, Impulse);

			UProjectileMovementComponent* ProjectileMovement = Cast<UProjectileMovementComponent>(DismembermentTarget->GetComponentByClass(UProjectileMovementComponent::StaticClass()));
			if (ProjectileMovement)
			{
				ProjectileMovement->bRotationFollowsVelocity = true; // 旋转跟随速度方向
				ProjectileMovement->Velocity = (Impulse.GetSafeNormal() * (1.0f - UpVectorWeight) + UpVectorWeight * FVector(0.0f, 0.0f, 1.0f)) * (ImpulseOverride > 0 ? ImpulseOverride : Impulse.Size());
#if WITH_EDITOR
				if (DebugDraw)
				{
					// 绘制调试箭头
					DrawDebugDirectionalArrow(
						World,
						SocketTransf.GetLocation(),
						SocketTransf.GetLocation() + Impulse.GetSafeNormal() * 100.0f,
						10.0f,
						FColor::Green,
						false,
						DebugDrawLifeTime,
						0,
						1.0f
					);
					DrawDebugDirectionalArrow(
						World,
						SocketTransf.GetLocation(),
						SocketTransf.GetLocation() + ProjectileMovement->Velocity.GetSafeNormal() * 100.0f,
						10.0f,
						FColor::Red,
						false,
						DebugDrawLifeTime,
						0,
						1.0f
					);
				}
#endif
				DismembermentTarget->DismembermentRepData.Impulse = ProjectileMovement->Velocity;
			}
		}

		//Add reference to list
		SpawnedBodyParts.Add(DismembermentTarget);
	}
	UGameplayStatics::FinishSpawningActor(DismembermentTarget, SocketTransf);
}

void UNeonAIDismembermentComponent::ClientDismemberLimb(const FName& BoneName, const FVector& Impulse, USkeletalMeshComponent* DismemberMesh)
{
	if (bDisableDismemberment || DismemberMesh == nullptr)
		return;

	if (MissingLimbs.Contains(BoneName))
		return;

	if (IsLimbMapOutdated())
		UpdateLimbMap();

	PreDismemberment(BoneName, Impulse);

	// Hide the Limb of there Characters Mesh
	AllMeshes->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);

	/* Break Constraint so that the limbs physics are not being simulated, This can cause weird things like getting an arm caught on something even tho the arm does not exist. */
	AllMeshes->BreakConstraint(FVector(0), FVector(0), BoneName);

	DismemberMesh->ComponentTags.Add("Dismembered Limb");
	UNeonAIDismemberedAnimInstance* AnimInstance = Cast<UNeonAIDismemberedAnimInstance>(DismemberMesh->GetAnimInstance());
	if (AnimInstance)
		AnimInstance->Limb = BoneName;

	CopyMeshData(GetSkeletalMeshComponent(), DismemberMesh);
	CopyAttachedChildMeshes(BoneName, DismemberMesh);

	/* Removes any limbs that have already been dismembered */
	RemovePreviouslyDismemberedLimbs(DismemberMesh);
	BeginFrameDelayedDismemberment(DismemberMesh, BoneName, Impulse);
}