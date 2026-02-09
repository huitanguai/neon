
class UNeon3DModelShowASSubSystem : UNeon3DModelShowSubSystem
{

protected
	TMap<int32, UMaterialInstanceDynamic> CameraIDToMMIMap;
	TMap<int32, UCanvasRenderTarget2D> CameraIDToRenderTarget2DMap;
	AActor TargetActor = nullptr;
	FRotator InitialRotation;
	bool bIsInterpolating = false;

    UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
	}

    UFUNCTION(BlueprintOverride)
    protected void OnPreDestroy()
    {
        TargetActor = nullptr;
        System::ClearTimer(this, "InterpolateToInitialRotation");
    }

	UFUNCTION(BlueprintOverride)
	void OnPreWorldBeginPlay(UWorld CurWorld)
	{
		TargetActor = nullptr;
		bIsInterpolating = false;
		System::ClearTimer(this, "InterpolateToInitialRotation");
		Destroy3DModelLevel();	
	}

	//todo 支持多镜头，暂时只支持一个镜头
	UFUNCTION()
	void SetImageByCameraID(int32 CameraID, UImage Image)
	{
		if(CameraID <= 0 || !Image.IsValid_())
		{
			return;
		}
		
        if(StreamingLevel.IsValid_())
        {
            auto PersistentLevel = StreamingLevel.GetLoadedLevel();
            for (auto Actor : PersistentLevel.GetActors())
            {
			
				if(Actor.GetActorNameOrLabel() == n"2DCamera")
				{
					//todo 支持多镜头，暂时只支持一个镜头
					auto Capture2D = Cast<ASceneCapture2D>(Actor);
					if (Capture2D != nullptr)
					{
						Capture2D.CaptureComponent2D.TextureTarget = GetOrCreateRT2D_Internal(CameraID);
						auto MediaMaterialInstance = GetOrCreateMMI_Internal(CameraID);
						if(MediaMaterialInstance.IsValid_())
						{
							Image.SetBrushFromMaterial(MediaMaterialInstance);
							Image.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
						}
						
					}
					continue;
				}

			
				if(Actor.GetActorNameOrLabel() == n"TargetActor")
				{
					TargetActor = Actor;
					auto TagetMesh = LoadObject(TargetActor, "/Engine/BasicShapes/Cube.Cube");
					auto TagetMeshComp = TargetActor.CreateComponent(UStaticMeshComponent);
					TagetMeshComp.SetStaticMesh(Cast<UStaticMesh>(TagetMesh));
		

					InitialRotation = TargetActor.GetActorRotation();
					bIsInterpolating = false;
				}
            }
        }
	}

	UFUNCTION()
	void RotateTargetActor(float PitchDelta, float YawDelta)
	{
		if(TargetActor.IsValid_())
		{
			if(bIsInterpolating)
			{
				bIsInterpolating = false;
				System::ClearTimer(this, "InterpolateToInitialRotation");
			}
			TargetActor.AddActorLocalRotation(FRotator(PitchDelta, YawDelta, 0.0f));
		}
	}

	UFUNCTION()
	void StartInterpolateToInitialRotation()
	{
		if(TargetActor.IsValid_() && !bIsInterpolating)
		{
			bIsInterpolating = true;
			System::SetTimer(this, "InterpolateToInitialRotation", 0.016f, true);
		}
	}

	UFUNCTION()
	void InterpolateToInitialRotation()
	{
		if(!TargetActor.IsValid_())
		{
			bIsInterpolating = false;
			System::ClearTimer(this, "InterpolateToInitialRotation");
			return;
		}

		FRotator CurrentRotation = TargetActor.GetActorRotation();
		FRotator TargetRotation = InitialRotation;
		
		float Alpha = 0.1f;
		FRotator NewRotation = Math::LerpShortestPath(CurrentRotation, TargetRotation, Alpha);
		
		TargetActor.SetActorRotation(NewRotation);
		
		if(CurrentRotation.Equals(TargetRotation, 0.1f))
		{
			TargetActor.SetActorRotation(TargetRotation);
			bIsInterpolating = false;
			System::ClearTimer(this, "InterpolateToInitialRotation");
		}
	}

	UMaterialInstanceDynamic GetOrCreateMMI_Internal(int32 CameraID)
	{
		if(CameraIDToMMIMap.Contains(CameraID))
		{
			return CameraIDToMMIMap[CameraID];
		}
		else
		{
			UMaterialInstanceDynamic MediaMaterialInstance = nullptr;
			auto RenderTarget2D = GetOrCreateRT2D_Internal(CameraID);
			
			// 创建动态材质实例
			FUMGExtResConfig ResCfg;
			auto DataHelper = UNeonUIMgr::Get().GetConfigDataHelper();
			if(DataHelper.IsValid_())
			{
				DataHelper.DT_ResCfgData.FindRow(n"M_Default3DModelShowMat", ResCfg);
				UObject BaseMaterialObj = LoadObject(this, ResCfg.ResObjSoftPtr.GetLongPackageName());
				UMaterialInterface BaseMaterial = Cast<UMaterialInterface>(BaseMaterialObj);
				if(BaseMaterial.IsValid_())
				{
					MediaMaterialInstance = Material::CreateDynamicMaterialInstance(BaseMaterial);
					if(MediaMaterialInstance.IsValid_() && RenderTarget2D.IsValid_())
					{
						// 默认MediaTexture材质参数名通常为"Texture"或"MediaTexture"
						MediaMaterialInstance.SetTextureParameterValue(n"Texture", RenderTarget2D);
					}
				}
				CameraIDToMMIMap.Add(CameraID, MediaMaterialInstance);
			}
			return MediaMaterialInstance;
		}
	}

	UCanvasRenderTarget2D GetOrCreateRT2D_Internal(int32 CameraID)
	{
		if(CameraIDToRenderTarget2DMap.Contains(CameraID))
		{
			return CameraIDToRenderTarget2DMap[CameraID];
		}
		else
		{
			auto RenderTarget2D = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(UCanvasRenderTarget2D);
			CameraIDToRenderTarget2DMap.Add(CameraID, RenderTarget2D);
			return RenderTarget2D;
		}
	}

}