#include "ProjectileFragment_Nuke.h"
#include "AkGameplayStatics.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/World.h"
#include "LyraLogChannels.h"
#include "NiagaraComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(ProjectileFragment_Nuke)

void UProjectileFragment_Nuke::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	if (!IsValid(Projectile))
	{
		return;
	}
	auto CurrWorld = Projectile->GetWorld();
	if(!IsValid(CurrWorld))
	{
		return;
	}

	// 客户端表现逻辑: 发送镜头后处理事件
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(CurrWorld))
	{
		auto LocalPC = CurrWorld->GetFirstPlayerController();
		if (!IsValid(LocalPC))
		{
			return;
		}

		// 获取本地主控端控制器
		if (bEnableDistCheck && IsValid(LocalPC->GetPawn()))
		{
			float Dist = FVector::Dist(LocalPC->GetPawn()->GetActorLocation(), Location);
			if (Dist > CamaraEffectRadius)
			{
				// 当前玩家距离核弹爆炸中心过远, 则不处理
				return;
			}
		}

		// 发送镜头后处理事件
		if (auto PostProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(LocalPC))
		{
			TArray<FString> Args;
			Args.Add(Location.ToString());
			PostProcessMgrCom->StartCameraPostProcessByTagWithArgs(NukeExplosionTag, Args);

			// 处理核爆后的Bloom
			PostProcessMgrCom->StartCameraPostProcessByTag(NukeBloomTag);
		}
	}
}