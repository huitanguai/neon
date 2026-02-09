enum ETaskCircleState
{
    //未开始
    WaitForStartState,
    //进度推进
    StartState,
    // 进度倒退
    BackState,
    //进度暂停
    PauseState,
}

class ASurviveCircle:AActor
{
    UPROPERTY()
    float CircleDefLen = 10;

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot)
    UNiagaraComponent VFXVolume;

    UPROPERTY()
    UMaterialInstanceDynamic DynamicVolMaterial;

    UPROPERTY()
    UMaterialInterface VolMaterial;

    UFUNCTION()
    void SetData(FSurviveCircleDesc CircleInfo)
    {
        FVector PosLocation;
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(Character != nullptr)
        {
            PosLocation = Character.GetActorLocation();
        }
        UTaskComponent TaskComponent = Neon::GetTaskComponent(Gameplay::GetPlayerController(0));
        if(TaskComponent != nullptr)
        {
            TArray<AActor> TempActorList = TaskComponent.GetLocationActorList(CircleInfo.CircleID);
            for(auto KeyValue : TempActorList)
            {
                PosLocation = KeyValue.GetActorLocation();
            }
        }
        this.SetActorLocation(PosLocation);
        
        int32 CircleLen = CircleInfo.CircleLen;
        float Scale = float(CircleLen)/float(CircleDefLen);
        this.SetActorScale3D(FVector(Scale,Scale,Scale));
        
        if(VolMaterial != nullptr)
        {
            DynamicVolMaterial = Material::CreateDynamicMaterialInstance(VolMaterial);
        }
        

    }

    void ShowTime(float TimeRate,ETaskCircleState CircleState)
    {
        if(DynamicVolMaterial != nullptr)
        {
            float Patternspeed = 0;
            float Blinkscale = 0;
            float OnlyMark = 0;
            float MarkNum = 60;
            FLinearColor CColor = FLinearColor(1, 1, 1, 1);
            switch(CircleState)
            {
                case ETaskCircleState::WaitForStartState:
                    OnlyMark = 1;
                    MarkNum = 80908;
                    Blinkscale = 1;
                    Patternspeed = 0;
                    CColor = FLinearColor(1, 1, 1,1);
                break;

                case ETaskCircleState::StartState:
                    OnlyMark = 0;
                    MarkNum = 60;
                    Blinkscale = 1;
                    Patternspeed = 1;
                    CColor = FLinearColor(1, 1, 1, 1);
                break;

                case ETaskCircleState::BackState:
                    OnlyMark = 0;
                    MarkNum = 60;
                    Blinkscale = 0;
                    Patternspeed = 0;
                    CColor = FLinearColor(0.799, 0.156, 0.015, 1);
                break;

                case ETaskCircleState::PauseState:
                    OnlyMark = 1;
                    MarkNum = 77777;
                    Blinkscale = 1;
                    Patternspeed = 0;
                    CColor = FLinearColor(0.799, 0.156, 0.015, 1);
                break;
            }
            
            DynamicVolMaterial.SetScalarParameterValue(n"Timer",TimeRate);
            DynamicVolMaterial.SetScalarParameterValue(n"OnlyMark",OnlyMark);
            DynamicVolMaterial.SetScalarParameterValue(n"MarkNum",MarkNum);
            VFXVolume.SetVariableMaterial(n"NS_Matertial",DynamicVolMaterial);
            VFXVolume.SetVariableLinearColor(n"Linear Color",CColor);
            VFXVolume.SetFloatParameter(n"Blink_scale",Blinkscale);
            VFXVolume.SetFloatParameter(n"Pattern_speed",Patternspeed);
        }
    }
    
}