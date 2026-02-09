#include "NeonAttackCollisionNotify.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Components/NeonAttackCollisionComponent.h"

UNeonAttackCollisionNotify::UNeonAttackCollisionNotify()
{
	NotifyName = TEXT("ActivateAttackCollision");
}

// activate collision on notify begin
void UNeonAttackCollisionNotify::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	if (MeshComp)
	{
		if ( AActor* Owner = MeshComp->GetOwner() )
		{
			if( UNeonAttackCollisionComponent* AttackCollisionComponent = Cast<UNeonAttackCollisionComponent>(Owner->GetComponentByClass(UNeonAttackCollisionComponent::StaticClass() ) ) )
			{
				AttackCollisionComponent->ActivateCollision(AttackCollisionSockets, AttackGameplayTag);
			}
		}
	}
}

// deactivate collision on notify end
void UNeonAttackCollisionNotify::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (MeshComp)
	{
		if (AActor* Owner = MeshComp->GetOwner())
		{
			if(UNeonAttackCollisionComponent* CollisionHandlerComponent = Cast<UNeonAttackCollisionComponent>(Owner->GetComponentByClass(UNeonAttackCollisionComponent::StaticClass())))
			{
				CollisionHandlerComponent->DeactivateCollision();
			}
		}
	}
}

FString UNeonAttackCollisionNotify::GetNotifyName_Implementation() const
{
	return "ActivateAttackCollision";
}

