


// For example, we can make a new Actor class
class ASkillPostProcessVolumeActor : AActor
{
	//后处理组件
	UPROPERTY(DefaultComponent, RootComponent)
	UPostProcessComponent PostProcessComp;

	default bReplicates = false;
	//后处理材质动态实例
	UPROPERTY()
	UMaterialInstanceDynamic SkillPostProcessMaterial;

	//时间戳
	float TimerStemp = 0.f;
	//目标持续时间
	float TargetDuration = 0.f;

	//使用定时器平滑过渡权重
	FTimerHandle BlendInHandle;
	// //权重曲线
	// UCurveFloat BlendCurve;
	// //需要修改的参数
	// FName ParameterName;
	TMap<FName,UCurveFloat> PostProcessParameterMap;

	

	//初始化后处理材质
	UFUNCTION()
	void InitPostProcessMaterial(UMaterialInterface InMaterial)
	{
		if(InMaterial == nullptr || PostProcessComp == nullptr) return;
		//清空数据，创建动态材质实例
		PostProcessComp.Settings.WeightedBlendables.Array.Empty();
		SkillPostProcessMaterial = nullptr;
		SkillPostProcessMaterial = Material::CreateDynamicMaterialInstance(InMaterial, FName("DynamicMaterialInst"), EMIDCreationFlags::None);
		FWeightedBlendable TempBlendable;
		TempBlendable.Weight = 0.f;
		TempBlendable.Object = SkillPostProcessMaterial;
		PostProcessComp.Settings.WeightedBlendables.Array.Add(TempBlendable);
	}

	UFUNCTION()
	void ActivatePostProcessEffect(float Duration,TMap<FName,UCurveFloat> ParameterMap,float TargetWeight = 1.f,)
	{
		if(SkillPostProcessMaterial == nullptr || PostProcessComp == nullptr) return;
		PostProcessComp.Settings.WeightedBlendables.Array[0].Weight = TargetWeight;
		BlendInHandle = System::SetTimerByName(this, n"BlendInTick", 0.01f, true);
		//记录持续时间
		TargetDuration = Duration;
		PostProcessParameterMap = ParameterMap;
		
	}
	UFUNCTION()
	void BlendInTick()
	{
		if(SkillPostProcessMaterial == nullptr || PostProcessComp == nullptr) return;
		TimerStemp += 0.01f;
		//超时清理
		if(TimerStemp >= TargetDuration)
		{
			StopVolumeEffect();
			return;
		}
		//SkillPostProcessMaterial.SetScalarParameterValue
		for(auto Pair : PostProcessParameterMap)
		{
			if(Pair.GetValue() != nullptr && Pair.GetKey() != NAME_None) 
			{
				SkillPostProcessMaterial.SetScalarParameterValue(Pair.GetKey(), Pair.GetValue().GetFloatValue(TimerStemp));
			}
		}
	}
	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		StopVolumeEffect();
	}
	
	UFUNCTION()
	void StopVolumeEffect()
	{
		System::ClearAndInvalidateTimerHandle(BlendInHandle);
		TimerStemp = 0.f;
	}
};