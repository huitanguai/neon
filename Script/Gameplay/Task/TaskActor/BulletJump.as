// 玩家打怪触发跳弹时，接收消息
UCLASS()
class ABulletJumpBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        UNeonGlobalWeaponSubsystem GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(GlobalWeaponSubsystem))
        {
            GlobalWeaponSubsystem.OnCharacterBulletJump.AddUFunction(this, n"OnCharacterBulletJump");
        }
    }

    UFUNCTION()
    void OnCharacterBulletJump(ALyraCharacter FireCharacter, ULyraEquipmentInstance WeaponEquipmentInstanceInstance, FHitResult& HitResult)//ANeonCharacter Character, FVector_NetQuantizeNormal JumpDirection)
    {
        Log(n"LogStateTree", "ABulletJumpBase_AS::OnCharacterBulletJump");
        if(IsValid(FireCharacter))
        {
            OnCharacterBulletJumpImpl();
        }
    }

    UFUNCTION()
    void OnCharacterBulletJumpImpl()
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UNeonGlobalWeaponSubsystem GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(GlobalWeaponSubsystem))
        {
            GlobalWeaponSubsystem.OnCharacterBulletJump.Unbind(this, n"OnCharacterBulletJump");
        }
    }
}