UCLASS()
class ANeonMiniMap_DrawMonster : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent MiniMapRootComponent;

	UPROPERTY(Category = "Config")
    double MonsterIconDistanceThreshold = 10000.f; //怪物图标显示距离阈值

    UPROPERTY(Category = "Config")
	UMaterialInterface BackgroundMat; // 绘制黑底用的材质

    UPROPERTY(Category = "Config")
    UMaterialInterface MonsterMat; // 绘制怪物点用的材质

	UPROPERTY(Category = "Config")
	UTextureRenderTarget2D TargetMap; // 渲染目标纹理

    UPROPERTY(Category = "Config")
    float CommonMonsterDotSize = 400.f; // 普通怪点大小

	UPROPERTY(Category = "Config")
    float CommonMonsterStrength = .2f; // 普通怪强度

	UPROPERTY(Category = "Config")
    float CommonMonsterFalloff = 1.5f; // 普通怪衰减

    UPROPERTY(Category = "Config")
    float EliteMonsterDotSize = 500.f; // 精英怪点大小

	UPROPERTY(Category = "Config")
    float EliteMonsterStrength = 2.f; // 精英怪强度

	UPROPERTY(Category = "Config")
    float EliteMonsterFalloff = 1.f; // 精英怪衰减

	UPROPERTY(Category = "Config")
	FVector4 MonsterPosSizeStrength; 
	
	UPROPERTY(Category = "Config")
	float FalloffPower; 

	private APlayerController LocalPlayerController;
	private ALyraCharacter LocalCharacter;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
        
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
        
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
        if(!HasAuthority())
		{
			DrawMonsterMap();
		}
	}

	UFUNCTION()
	void DrawMonsterMap()
	{
		//UKismetRenderingLibrary::DrawMaterialToRenderTarget();
		if (SetupPlayer())
		{
			FVector CharacterLocation = LocalCharacter.GetActorLocation();

			TArray<AActor> Monsters;
            Gameplay::GetAllActorsOfClass(ANeonAICharacter,Monsters);

			Rendering::DrawMaterialToRenderTarget(TargetMap, BackgroundMat);
            for (AActor Monster : Monsters)
            {
                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Monster);
                if (!IsValid(AICharacter) || !AICharacter.IsAlive())
                {
                    continue;
                }

                FVector MonsterLocation = AICharacter.GetActorLocation();
                double Distance = MonsterLocation.Distance(CharacterLocation);
                FVector WorldOffset = MonsterLocation - CharacterLocation;

                if (Distance < MonsterIconDistanceThreshold)
                {
                    auto Size = AICharacter.GetMonsterSizeType();
					FVector2D MapPos = FVector2D(-WorldOffset.Y, WorldOffset.X) / MonsterIconDistanceThreshold;
					MapPos += FVector2D(0.5, 0.5);
					if (Size == ENeonMonsterSizeType::Tiny || Size == ENeonMonsterSizeType::Small || Size == ENeonMonsterSizeType::Medium)
                    {
                        float DotSize = CommonMonsterDotSize / 2.0 / MonsterIconDistanceThreshold;
						MonsterPosSizeStrength = FVector4(MapPos.X, MapPos.Y, DotSize, CommonMonsterStrength);
						FalloffPower = CommonMonsterFalloff;
                    }
                    else
                    {
                        float DotSize = EliteMonsterDotSize / 2.0 / MonsterIconDistanceThreshold;
						MonsterPosSizeStrength = FVector4(MapPos.X, MapPos.Y, DotSize, EliteMonsterStrength);
						FalloffPower = EliteMonsterFalloff;
                    }
					
					UMaterialInstanceDynamic MID_Monster = Material::CreateDynamicMaterialInstance(MonsterMat);
					MID_Monster.SetVectorParameterValue(n"Pos", FLinearColor(MonsterPosSizeStrength.X, MonsterPosSizeStrength.Y, 0.f, 0.f));
					MID_Monster.SetScalarParameterValue(n"Size",MonsterPosSizeStrength.Z);
					MID_Monster.SetScalarParameterValue(n"Strength", MonsterPosSizeStrength.W);
					MID_Monster.SetScalarParameterValue(n"FalloffPower", FalloffPower);

					Rendering::DrawMaterialToRenderTarget(TargetMap, MID_Monster);
                }
            }
		}
	}

	UFUNCTION()
	bool SetupPlayer()
	{
		if(!IsValid(LocalPlayerController) || !IsValid(LocalCharacter))
        {
            LocalPlayerController = Gameplay::GetPlayerController(0);
            if(IsValid(LocalPlayerController))
            {
                LocalCharacter = Cast<ALyraCharacter>(LocalPlayerController.GetControlledPawn());
            }
        }
		return true;
	}
}