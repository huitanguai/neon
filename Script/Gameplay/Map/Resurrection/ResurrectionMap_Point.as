class AResurrectionMap_Point : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent ResurrectionRootComponent;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    UStaticMeshComponent Top;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    UStaticMeshComponent Bottom;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    UStaticMeshComponent Middle;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    UStaticMeshComponent Line;

    UPROPERTY(DefaultComponent,Attach = ResurrectionRootComponent)
    UWidgetComponent Widget;

    UMaterialInstanceDynamic TopMID = nullptr;
	UMaterialInstanceDynamic BottomMID = nullptr;
	UMaterialInstanceDynamic MiddleMID = nullptr;
	UMaterialInstanceDynamic LineMID = nullptr;

    UPROPERTY(EditDefaultsOnly)
	float ChangeTime = 1.f;

	UPROPERTY(EditDefaultsOnly)
	float RandomTime = 4.f;

	UPROPERTY(EditDefaultsOnly)
	float MoveDistance = 15.f;

	UPROPERTY(EditDefaultsOnly)
	float TargetAlpha = 0.15f;

	float Timer = 0.0f;

	bool IsSelected = false;
	bool IsDeselected = false;
	bool IsRandom = false;

	bool IsNextTickOver = false;

	FVector OriginPos = FVector(0.f, 0.f, 0.f);
	FVector TopPos = FVector(0.f, 0.f, 0.f);
	FVector BottomPos = FVector(0.f, 0.f, 0.f);


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        TopMID = Top.CreateDynamicMaterialInstance(0);
        BottomMID = Bottom.CreateDynamicMaterialInstance(0);
        MiddleMID = Middle.CreateDynamicMaterialInstance(0);
        LineMID = Line.CreateDynamicMaterialInstance(0);
    }


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (IsSelected)
        {
            TBMoveByTime(DeltaSeconds, true, IsSelected);
        }
        else if(IsDeselected)
        {
            TBMoveByTime(DeltaSeconds, false, IsDeselected);
        }
    }

    void ResetState()
    {
        Top.SetRelativeLocation(OriginPos);
        Bottom.SetRelativeLocation(OriginPos);
        LineMID.SetScalarParameterValue(FName("ProgressValue"), 0.f);
        MiddleMID.SetScalarParameterValue(FName("Alpha"), 0.f);
        UResurrectionLabelWidget ResurrectionLabelHUDWidget = Cast<UResurrectionLabelWidget>(Widget.GetWidget());
        if (IsValid(ResurrectionLabelHUDWidget))
        {
            ResurrectionLabelHUDWidget.ResetState();
        }
    }

    void TBMoveByTime(float DeltaTime, bool Forward, bool& flag)
    {
        Timer += DeltaTime;
        float alpha = Timer / ChangeTime;
        if (alpha < 1.f )
        {
            if (Forward)
            {
                Top.SetRelativeLocation(Math::Lerp(OriginPos, TopPos, alpha));
                Bottom.SetRelativeLocation(Math::Lerp(OriginPos, BottomPos, alpha));
                LineMID.SetScalarParameterValue(FName("ProgressValue"), alpha);
                MiddleMID.SetScalarParameterValue(FName("Alpha"), Math::Lerp(0.0, TargetAlpha, alpha));
            }
            else
            {
                Top.SetRelativeLocation(Math::Lerp(TopPos, OriginPos, alpha));
                Bottom.SetRelativeLocation(Math::Lerp(BottomPos, OriginPos, alpha));
                LineMID.SetScalarParameterValue(FName("ProgressValue"), 1.0 - alpha);
                MiddleMID.SetScalarParameterValue(FName("Alpha"), Math::Lerp(TargetAlpha, 0.0, alpha));
            }
            IsNextTickOver = false;
        }
        else if(!IsNextTickOver)
        {
            if (Forward)
            {
                Top.SetRelativeLocation(TopPos);
                Bottom.SetRelativeLocation(BottomPos);
                LineMID.SetScalarParameterValue(FName("ProgressValue"), 1.f);
                MiddleMID.SetScalarParameterValue(FName("Alpha"), TargetAlpha);
            }
            else
            {
                Top.SetRelativeLocation(OriginPos);
                Bottom.SetRelativeLocation(OriginPos);
                LineMID.SetScalarParameterValue(FName("ProgressValue"), 0.f);
                MiddleMID.SetScalarParameterValue(FName("Alpha"), 0.f);
            }
            IsNextTickOver = true;
        }
        else
        {
            flag = false;
            Timer = 0.0;
        }
    }

    void Flash(float DeltaTime, bool& flag)
    {
        Timer += DeltaTime;
        float alpha = Timer / RandomTime;
        if (alpha < 1.0)
        {
            TopMID.SetScalarParameterValue(FName("IsRandom"), 1.0 );
            BottomMID.SetScalarParameterValue(FName("IsRandom"), 1.0);
            MiddleMID.SetScalarParameterValue(FName("IsFlash"), 0.0);
        }
        else
        {
            flag = false;
            TopMID.SetScalarParameterValue(FName("IsRandom"), 0.0);
            BottomMID.SetScalarParameterValue(FName("IsRandom"), 0.0);
            MiddleMID.SetScalarParameterValue(FName("IsFlash"), 1.0);
            Timer = 0.0;
        }
    }

    void Selected()
    {
        IsSelected = true;
        Widget.SetHiddenInGame(false);
        UResurrectionLabelWidget ResurrectionLabelHUDWidget = Cast<UResurrectionLabelWidget>(Widget.GetWidget());
        if (IsValid(ResurrectionLabelHUDWidget))
        {
            ResurrectionLabelHUDWidget.PlayStartAnimation();
        }
        
    }

    void Deselected()
    {
        IsDeselected = true;
        UResurrectionLabelWidget ResurrectionLabelHUDWidget = Cast<UResurrectionLabelWidget>(Widget.GetWidget());
        if (IsValid(ResurrectionLabelHUDWidget))
        {
            ResurrectionLabelHUDWidget.PlayOutAnimation(this);
        }
    }

    void HideResurrectionPointWidget()
    {
        Widget.SetHiddenInGame(true);
    }


}