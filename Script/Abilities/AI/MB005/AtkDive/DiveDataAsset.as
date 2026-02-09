








UCLASS()
class UDiveDataAsset : UPrimaryDataAsset
{
	


	//是否绘制检测体
    UPROPERTY(EditDefaultsOnly,Category = "DrawDebugCollision")
    bool bIsDrawCollision = false;


	//俯冲蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Montage")
    TObjectPtr<UAnimMontage> AdvanceMontage;

    //俯冲曲线表
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Cuver")
    TObjectPtr<UCurveVector> DiveCurve;

    //俯冲伤害
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Damage")
    float DiveDamage;

    UPROPERTY()
    TSubclassOf<AActor> ReturnPointClass;

};