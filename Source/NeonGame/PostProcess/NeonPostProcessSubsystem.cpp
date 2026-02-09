// Fill out your copyright notice in the Description page of Project Settings.
#include "PostProcess/NeonPostProcessSubsystem.h"

#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tools/NeonLogSetting.h"

FPostProcessMission::FPostProcessMission(const FPostProcessMissionInfo& Info)
{
    Material = Info.Material;
    WeightMode = Info.WeightMode;
    bRepeatable = Info.bRepeatable;
    bInterruptible = Info.bInterruptible;
    Times = Info.Times;
    Weights = Info.Weights;
    Curve = Info.Curve;
    DynamicChangeValues = Info.DynamicChangeValues;
    Priority = Info.Priority;
}

// Sets default values
UNeonPostProcessSubsystem::UNeonPostProcessSubsystem()
{
    PPMaterials = nullptr;
    Missions.Empty();
}

// Called when the game starts or when spawned
void UNeonPostProcessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    CreatePostProcessVolume();
}

// Called when the game end
void UNeonPostProcessSubsystem::Deinitialize()
{
    Super::Deinitialize();
    if (GlobalPostProcessVolume && GetWorld())
    {
        GlobalPostProcessVolume->Destroy();
        GlobalPostProcessVolume = nullptr;
        NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("全局后处理体积已销毁"));
    }
    PPMaterials = nullptr;
    Missions.Empty();
}

// Called every frame
void UNeonPostProcessSubsystem::Tick(const float DeltaTime)
{
    UTickableWorldSubsystem::Tick(DeltaTime);
    //UWorld* World = GetWorld();
    //bool bIsGameWorld = World->IsGameWorld();
    //ExecuteMissions(DeltaTime);
    TickScanMaterial(DeltaTime);
}

TStatId UNeonPostProcessSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonPostProcessSubSystem, STATGROUP_Tickables);
}

void UNeonPostProcessSubsystem::CreatePostProcessVolume()
{
    if (!GetWorld() || GlobalPostProcessVolume)
    {
        NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("全局后处理体积已存在"));
        return;
    }
    if (!(GetWorld()->IsGameWorld()))
    {
        NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("非运行时关卡，不创建"));
        return;
    }
    // 在世界中生成一个新的后处理体积
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = nullptr;
    SpawnParams.Instigator = nullptr;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // 将后处理体积放在世界原点，它会影响整个世界
    GlobalPostProcessVolume = GetWorld()->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("正在创建全局后处理体积"));
    if (GlobalPostProcessVolume)
    {
        // 配置后处理体积以影响整个世界
        GlobalPostProcessVolume->bUnbound = true; // 无边界，影响整个世界
        GlobalPostProcessVolume->Priority = 10.0f; // 设置高优先级，确保它覆盖其他后处理体积
        GlobalPostProcessVolume->bEnabled = true;
        // 初始清空后处理材质
        GlobalPostProcessVolume->Settings.WeightedBlendables.Array.Empty();
        // ָ指针指向队列
        PPMaterials = &GlobalPostProcessVolume->Settings.WeightedBlendables.Array;
        // 首位置空，用于环境后处理材质
        AddMaterial();
#pragma region TempCode
        if (!Missions.IsEmpty())
        {
            TArray<FPostProcessMission> MissionInfos;
            for (int i = 0; i < Missions.Num(); i++)
                MissionInfos.Add(Missions[i]);
            Missions.Empty();
            for (int i = 0; i < MissionInfos.Num(); i++)
                NewMission(MissionInfos[i], Missions);
        }
#pragma endregion
    }
    else
    {
        NEON_UE_LOG(this, LogNeonCamera, Error, TEXT("无法创建全局后处理体积"));
    }
}

int32 UNeonPostProcessSubsystem::FindMaterialIndex(UMaterialInstance* Material) const
{
    if (!Material)
        return INDEX_NONE;
    for (int32 i = 0; i < PPMaterials->Num(); i++)
    {
        if ((*PPMaterials)[i].Object == Material)
            return i;
    }
    return INDEX_NONE;
}

bool UNeonPostProcessSubsystem::IsValidIndex(const int32 Index) const
{
    if (Index >= 0 && Index < PPMaterials->Num())
    {
        if ((*PPMaterials)[Index].Object)
            return true;
        NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("后处理材质为空: %d"), Index);
    }
    NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("无效的后处理材质索引: %d"), Index);
    return false;
}

bool UNeonPostProcessSubsystem:: SetWeightByIndex(const int32 Index, const float InWeight, const bool bDynamic) const
{
    if (!GlobalPostProcessVolume)
    {
        NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("后处理体积未初始化"));
        return false;
    }
    if (IsValidIndex(Index))
    {
        (*PPMaterials)[Index].Weight = FMath::Clamp(InWeight, 0.0f, 1.0f);
        
        if (bDynamic)
        {
            Cast<UMaterialInstanceDynamic>((*PPMaterials)[Index].Object)->SetScalarParameterValue(FName("ProgressValue"), InWeight);
            (*PPMaterials)[Index].Weight = 1.0f;
        }
        else
            (*PPMaterials)[Index].Weight = FMath::Clamp(InWeight, 0.0f, 1.0f);
        return true;
    }
    return false;
}

float UNeonPostProcessSubsystem::GetWeightByIndex(const int32 Index) const
{
    if (IsValidIndex(Index))
        return (*PPMaterials)[Index].Weight;
    return -1;
}

int32 UNeonPostProcessSubsystem::AddMaterial(UMaterialInstance* Material, const float InWeight, const int32 Priority) const
{
    if (Priority < 0)
    {
        PPMaterials->Add(FWeightedBlendable(InWeight, Material));
        return 0;
    }
    int32 Index = 0;
    for (int32 i = 0; i < Missions.Num(); i++)
    {
        if (Missions[i].Priority < Priority)
            Index = Missions[i].Index > Index ? Missions[i].Index : Index;
    }
    PPMaterials->EmplaceAt(Index + 1,FWeightedBlendable(InWeight, Material));
    return Index + 1;
}
// 不删除的任务重复利用，需要找到对应的
int32 UNeonPostProcessSubsystem::FindMissionIndexByMaterial(UMaterialInstance* Material, TArray<FPostProcessMission>& TargetList)
{
    for (int32 i = 0; i < TargetList.Num(); i++)
    {
        if (Material == TargetList[i].Material)
            return i;
    }
    return INDEX_NONE;
}

// 判断任务信息是否合理
int32 UNeonPostProcessSubsystem::NewMission(FPostProcessMission MissionInfo, TArray<FPostProcessMission>& TargetList)
{
    // 检查是否存在材质实例
    if (!MissionInfo.Material)
        return INDEX_NONE;
    // 检查权重设置是否合理
    if (MissionInfo.WeightMode != EWeightMode::Standard)
    {
        if (FRichCurve *CacheCurve = MissionInfo.Curve.GetRichCurve();
            CacheCurve && !CacheCurve->Keys.IsEmpty())
        {
            const int32 LastIndex = CacheCurve->GetNumKeys() - 1;
            MissionInfo.Times.Y = CacheCurve->Keys[LastIndex].Time;
            MissionInfo.Weights.X = CacheCurve->Keys[0].Value;
            MissionInfo.Weights.Z = CacheCurve->Keys[LastIndex].Value;
        }
        else
        {
            NEON_UE_LOG(nullptr, LogNeonCamera, Error, TEXT("任务内容有误"));
            return INDEX_NONE;
        }
    }
    else if (MissionInfo.Times.X + MissionInfo.Times.Z > MissionInfo.Times.Y)
    {
        NEON_UE_LOG(nullptr, LogNeonCamera, Error, TEXT("任务内容有误"));
        return INDEX_NONE;
    }
    NEON_UE_LOG(nullptr, LogNeonCamera, Log, TEXT("任务新增: %i"), TargetList.Num());
    // 检测通过，添加任务
    TargetList.Add(MissionInfo);
    // 更新任务索引
    MissionInfo.SelfIndex = TargetList.Num() - 1;
    // 返回任务索引
    return MissionInfo.SelfIndex;
}

// 任务与材质同时销毁
bool UNeonPostProcessSubsystem::DeleteMission(const int32 Index)
{
    if (Index >= 0 && Index < Missions.Num())
    {
        //NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("尝试删除的索引: %d"), Missions[Index].Index);
        if (int32 mIndex = Missions[Index].Index; mIndex >= 0 && mIndex < PPMaterials->Num())
        {
            PPMaterials->RemoveAt(mIndex);
            Missions[Index].Index = INDEX_NONE;
            Missions[Index].SelfIndex = INDEX_NONE;
            Missions.RemoveAt(Index);
            return true;
        }
        else
            NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("无效的材质队列索引: %d"), mIndex);
    }
    else
        NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("无效的任务队列索引: %d"), Index);
    return false;
}

bool UNeonPostProcessSubsystem::ExecuteMissions(const float DeltaTime)
{
    bool bNeedUpdateIndex = false;
    for (int32 i = 0; i < Missions.Num(); i++)
    {
        // 材质索引是否需要更新
        if (bNeedUpdateIndex)
        {
            Missions[i].Index = FindMaterialIndex(Missions[i].Material);
            Missions[i].SelfIndex = i;
        }
        // 任务是否执行
        if (!Missions[i].IsEnable)
        {
            // 不再做删除判断，所有执行完的任务&材质都释放掉
            bNeedUpdateIndex = DeleteMission(i--); // 任务删除后，后续任务的材质索引均需要更新
        }
        else
        {
            
            // 更新任务时间
            UpdateCurrentTimeAndWeight(Missions[i], DeltaTime);
            // 执行任务
            if (Missions[i].Index != INDEX_NONE) // 非首次执行
            {
                SetWeightByIndex(Missions[i].Index, Missions[i].CurrentWeight, Missions[i].WeightMode == EWeightMode::Dynamic);
            }
            else // 首次执行
            {
                Missions[i].Index = AddMaterial(Missions[i].Material, Missions[i].CurrentWeight, Missions[i].Priority);
                Missions[i].SelfIndex = i;
                NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("材质入栈: %i"), Missions[i].Index);
            }
            // 更新执行情况
            Missions[i].IsEnable = UpdateIsEnable(Missions[i]);
        }
    }
    return true;
}
// 此函数不判断时间是否超出持续时间
void UNeonPostProcessSubsystem::UpdateCurrentTimeAndWeight(FPostProcessMission& Data, const float DeltaTime)
{
    Data.CurrentTime += DeltaTime;
    if (Data.WeightMode == EWeightMode::Standard)
    {
        const float StartFadeOutTime = Data.Times.Y - Data.Times.Z;
        if (Data.CurrentTime < Data.Times.X)// 淡入时间内
        {
            float Alpha = Data.CurrentTime / Data.Times.X;
            Data.CurrentWeight = FMath::Lerp(Data.Weights.X,Data.Weights.Y,Alpha);
        }
        else if (Data.CurrentTime > Data.Times.Y)// 持续时间外
            Data.CurrentWeight = Data.Weights.Z;
        else if (Data.CurrentTime > StartFadeOutTime)// 淡出时间内
        {
            float Alpha = (Data.CurrentTime - StartFadeOutTime) / Data.Times.Z;
            Data.CurrentWeight = FMath::Lerp(Data.Weights.Y,Data.Weights.Z,Alpha);
        }
        else// 固定时间内
            Data.CurrentWeight = Data.Weights.Y;
    }
    else
    {
        Data.CurrentWeight = FMath::Clamp(Data.Curve.GetRichCurve()->Eval(Data.CurrentTime), 0.0f, 1.0f);
    }  
}
// 此函数不直接修改传入参数
bool UNeonPostProcessSubsystem::UpdateIsEnable(const FPostProcessMission& Data) const
{
    if (Data.CurrentTime > Data.Times.Y)
    {
        const bool bDynamic = Data.WeightMode == EWeightMode::Dynamic;
        const bool Result = SetWeightByIndex(Data.Index, Data.Weights.Z, bDynamic);
        if (bDynamic)
            (*PPMaterials)[Data.Index].Weight = 0.0f;
        return Result;
    }
    return true;
}

bool UNeonPostProcessSubsystem::RestartMissionByIndex(const int32 Index, const float StartWeight, TArray<FPostProcessMission>& TargetList)
{
    if (Index >= 0 && Index < TargetList.Num())
    {
        TargetList[Index].CurrentTime = 0;
        TargetList[Index].CurrentWeight = FMath::Clamp(StartWeight, 0.0f, 1.0f);
        TargetList[Index].IsEnable = true;
        return true;
    }
    NEON_UE_LOG(nullptr, LogNeonCamera, Warning, TEXT("无效的任务队列索引: %d"), Index);
    return false;
}

int32 UNeonPostProcessSubsystem::PassMission(FPostProcessMissionInfo Origin, TArray<FPostProcessMission>& TargetList)
{
    if (Origin.WeightMode == EWeightMode::Dynamic)
    {
        const FString MIName = Origin.Material.GetFName().ToString();
        const FString MIDName = "MID_" + MIName.Right(MIName.Len() - 3);
        Origin.Material = UMaterialInstanceDynamic::Create(Origin.Material, nullptr, FName(MIDName));
    }
    else if (const int32 MissionIndex = UNeonPostProcessSubsystem::FindMissionIndexByMaterial(Origin.Material, TargetList);
            MissionIndex != INDEX_NONE && !Origin.bRepeatable)// 不可重复 且 任务已存在
    {
        RestartMissionByIndex(MissionIndex, Origin.Weights.X, TargetList);
        return MissionIndex;
    }
    return NewMission(FPostProcessMission(Origin), TargetList);
}

void UNeonPostProcessSubsystem::AddScanMaterial(UMaterialInterface* Material, AActor* Target, float InDuration)
{
    if (!Target || !Material)
    {
        return;
    }

    ProgressValue = 0.f;
    TargetActor = Target;
    Duration = InDuration;
    StartTime = GetWorld()->GetTimeSeconds();
    CurrentTime = StartTime;
    
    // 如果已有动态材质实例且引用的是同一个基础材质，则直接更新，不添加
    if (PlayerLocationPPMaterial)
    {
        if (PlayerLocationPPMaterial->Parent == Material) // 或者用 IsA 检查
        {
            PlayerLocationPPMaterial->SetScalarParameterValue("ProgressValue", 0);
            ScanBlendable.Weight = 1.0f; // 重新启用
            return;
        }
    }

    // 否则创建新的动态材质实例
    PlayerLocationPPMaterial = UMaterialInstanceDynamic::Create(Material, UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

    ScanBlendable.Object = PlayerLocationPPMaterial;
    ScanBlendable.Weight = 1.0f;

    PlayerLocationPPMaterial->SetScalarParameterValue("ProgressValue", 0);

    GlobalPostProcessVolume->Settings.WeightedBlendables.Array.Add(ScanBlendable);
}

void UNeonPostProcessSubsystem::TickScanMaterial(float DeltaTime)
{
    if (TargetActor && PlayerLocationPPMaterial)
    {
        FVector PlayerLocation = TargetActor->GetActorLocation();
        PlayerLocationPPMaterial->SetVectorParameterValue("ScanOrigin", FLinearColor(PlayerLocation.X, PlayerLocation.Y, PlayerLocation.Z, 0));
        PlayerLocationPPMaterial->SetScalarParameterValue("ProgressValue", (CurrentTime - StartTime) / Duration);
        CurrentTime += DeltaTime;
        if (CurrentTime - StartTime > Duration)
        {
            TargetActor = nullptr;
            ScanBlendable.Weight = 0.0f;
        }
    }
}

void UNeonPostProcessSubsystem::RemovePlayerLocationPostProcess()
{
    if (GlobalPostProcessVolume && PlayerLocationPPMaterial)
    {
        // 获取后处理材质队列
        TArray<FWeightedBlendable>& Blendables = GlobalPostProcessVolume->Settings.WeightedBlendables.Array;

        // 遍历并删除匹配的对象
        for (int32 i = Blendables.Num() - 1; i >= 0; --i)
        {
            if (Blendables[i].Object == PlayerLocationPPMaterial)
            {
                Blendables.RemoveAt(i);
            }
        }

        // 最后把指针清空
        PlayerLocationPPMaterial = nullptr;
    }
}

// TODO:竞争逻辑不严谨，需要再考虑
int32 UNeonPostProcessSubsystem::CompeteMission(const FPostProcessMissionInfo& Origin, const int32 Index)
{
    if (Index >= 0 && Index < Missions.Num())
        DeleteMission(Index);
    if (Index >= Missions.Num())
    {
        NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("无效的任务队列索引: %d"), Index);
        return INDEX_NONE;
    }
    return PassMission(Origin, Missions);
}