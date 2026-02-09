#include "VFXPerformanceTool.h"
#include "Editor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystemInstanceController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Stats/Stats.h"
#include "Stats/StatsData.h"
#include "Stats/StatsMisc.h"



#define LOCTEXT_NAMESPACE "VFXPerformanceTool"

void SVFXPerformanceTool::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Title", "特效生成"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
		]


		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(NSLOCTEXT("VFXPerformance", "Generate Number", "发射数量:"))
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(2.0f)
			[
				SNew(SNumericEntryBox<int>)
				.Value_Lambda([this]() { return EmitterNum; })
				.OnValueChanged_Lambda([this](int NewValue)
				{
					EmitterNum = NewValue;						
				})
				.MinValue(0)
				.MaxValue(10000)					
			]
		]
		

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this]() 
			{
				return IsScreenSpace ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([this](ECheckBoxState NewState)
			{
				IsScreenSpace = (NewState == ECheckBoxState::Checked);				
			})
			.Content()
			[
				SNew(STextBlock)
				.Text(NSLOCTEXT("VFXPerformance", "Screen Space", "屏幕空间发射"))
			]
		]
		
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() 
			{
				return IsScreenSpace ? EVisibility::Visible : EVisibility::Collapsed;
			})
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(2.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("VFXPerformance", "Depth Range", "深度范围:"))
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return DepthMin; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						DepthMin = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(10000.0f)					
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return DepthMax; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						DepthMax = NewValue;						
					})
					.MinValue(20.0f)
					.MaxValue(100000.0f)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(2.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("VFXPerformance", "Screen Position Range X", "屏幕空间X:"))
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return ScreenPositionRangeX.X; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						ScreenPositionRangeX.X = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(1.0f)					
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return ScreenPositionRangeX.Y; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						ScreenPositionRangeX.Y = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(1.0f)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(2.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("VFXPerformance", "Screen Position Range Y", "屏幕空间Y:"))
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return ScreenPositionRangeY.X; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						ScreenPositionRangeY.X = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(1.0f)					
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return ScreenPositionRangeY.Y; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						ScreenPositionRangeY.Y = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(1.0f)
				]
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() 
			{
				return IsScreenSpace ?  EVisibility::Collapsed : EVisibility::Visible;
			})
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(2.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("VFXPerformance", "Radius Range", "半径范围:"))
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return Radius; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						Radius = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(10000.0f)					
				]
				
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(2.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("VFXPerformance", "Height Range", "高度范围:"))
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return HeightMin; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						HeightMin = NewValue;						
					})
					.MinValue(-1000.0f)
					.MaxValue(10000.0f)					
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SNumericEntryBox<float>)
					.Value_Lambda([this]() { return HeightMax; })
					.OnValueChanged_Lambda([this](float NewValue)
					{
						HeightMax = NewValue;						
					})
					.MinValue(0.0f)
					.MaxValue(100000.0f)
				]
			]
		]


		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("VFX Asset", "选择一个特效资产:"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
			]
		]
		
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SAssignNew(VFXAssetSelector, SObjectPropertyEntryBox)
			.ObjectPath_Lambda([this]() -> FString {
			return VFXAsset ? VFXAsset->GetPathName() : FString();
				
			})
			.AllowedClass(UNiagaraSystem::StaticClass())
			.OnObjectChanged_Lambda([this](const FAssetData& AssetData) {
				if (AssetData.IsValid())
				{
					VFXAsset = Cast<UNiagaraSystem>(AssetData.GetAsset());
				}
				else
				{
					VFXAsset = nullptr;
				}
			
			
			})
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)		
		[
		SNew(SButton) // 创建一个按钮
		.Text(LOCTEXT("GenerateVFX", "生成特效")) // 设置按钮文本
		.ToolTipText(LOCTEXT("ChangeWeapon", "生成特效"))
		.OnClicked(this, &SVFXPerformanceTool::CreateVFXAsset)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(NSLOCTEXT("VFXPerformance", "GPU Performance Time Threshold", "GPU性能时间阈值:"))
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(2.0f)
			[
				SNew(SNumericEntryBox<float>)
				.Value_Lambda([this]() { return BiasThreshold; })
				.OnValueChanged_Lambda([this](float NewValue)
				{
					BiasThreshold = NewValue;						
				})
				.MinValue(0.0f)
				.MaxValue(5.0f)					
			]
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(5)
		[
			SAssignNew(StatusText, STextBlock)
			.AutoWrapText(true)
		]

		/*+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() 
			{
				return IsOverload ? EVisibility::Collapsed : EVisibility::Visible;
			})
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Great", "性能正常"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 40))
				.ColorAndOpacity(FSlateColor(FLinearColor::Green))
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() 
			{
				return IsOverload ? EVisibility::Visible : EVisibility::Collapsed;
			})
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Bad", "性能不合格"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 40))
				.ColorAndOpacity(FSlateColor(FLinearColor::Red))
			]
		]*/
		
	];
}


void SVFXPerformanceTool::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if ((!World) || !(World->IsGameWorld()))
	{
		ActiveEffects.Empty();

		return;
	}
		

	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	
	
	float FPS = 1.0f / InDeltaTime;
	
	int32 ParticleNum = 0;
	if (ActiveEffects.Num() > 0)
	{
		for (int i = 0; i < ActiveEffects.Num(); i++)
		{
			UNiagaraComponent* Instance = ActiveEffects[i];
			if (Instance == nullptr)
			{
				continue;
			}
			
			//TArrayView<FNiagaraEmitterInstanceRef> Emitters= Instance->GetSystemInstanceController()->GetSoloSystemInstance()->GetEmitters();
			FNiagaraSystemInstanceControllerPtr SystemInstanceController = Instance->GetSystemInstanceController();
			if (!SystemInstanceController.IsValid())
			{
				continue;
			}
			FNiagaraSystemInstance* SystemInstance = SystemInstanceController->GetSystemInstance_Unsafe();
			if (SystemInstance == nullptr)
			{
				continue;
			}
			TArrayView<FNiagaraEmitterInstanceRef> Emitters = SystemInstance->GetEmitters();

			if (Emitters.Num() > 0)
			{
				for (int j = 0; j < Emitters.Num(); j++)
				{
					FNiagaraEmitterInstanceRef Emitter = Emitters[j];
					ParticleNum += Emitter->GetNumParticles();
				}
			}
			else
			{
				return;
			}
		}
	}
	else
	{

		return;
	}

	//FRenderTargetPool::FStats Stats = FRenderTargetPool::GetStats();
	

	// Number of milliseconds the gamethread was used last frame
	const double RawGameThreadTime = FPlatformTime::ToMilliseconds(GGameThreadTime);

	// Number of milliseconds the renderthread was used last frame
	const double RawRenderThreadTime = FPlatformTime::ToMilliseconds(GRenderThreadTime);

	// Number of milliseconds the GPU was busy last frame
	const uint32 GPUCycles = RHIGetGPUFrameCycles();
	const double RawGPUFrameTime = FPlatformTime::ToMilliseconds(GPUCycles);

	if (MaxParticlesNum < ParticleNum)
	{
		MaxParticlesNum = ParticleNum;		
	}

	if (MaxGPUTime < RawGPUFrameTime)
	{
		MaxGPUTime = RawGPUFrameTime;
	}	

	if (!IsOverload)
	{
		if (MaxGPUTime - GPUAverageTime >BiasThreshold)
		{
			IsOverload = true;
		}
	}
	
	
	FString StatusMessage = FString::Printf(
		   
		   TEXT("帧率: %.4f\n")
		   
		   TEXT("粒子数量: %d \n")		   

		   TEXT("GPU 线程时间: %.4f ms\n")

		   TEXT("游戏线程时间: %.4f \n")

		   TEXT("最大粒子数量: %d \n")

		   TEXT("最大GPU时间: %.4f ms\n"),
		   

		   //TEXT("内存使用: %d MB"),
		   
		   FPS,
		   
		   //FPlatformMemory::GetStats().UsedPhysical / (1024.0f * 1024.0f),

		   ParticleNum,		   
		   
		   RawGPUFrameTime,
		   
		   RawGameThreadTime,

		   MaxParticlesNum,

		   MaxGPUTime
		   
	   );

	StatusText->SetText(FText::FromString(StatusMessage));
}

void SVFXPerformanceTool::GetCurrentCamera()
{

	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;

	if (World)
	{
		PlayerController = World->GetFirstPlayerController();				
		MainCharacter = Cast<ACharacter>(PlayerController->GetPawn());

		CameraManager = PlayerController->PlayerCameraManager;
		
	}
	
}

FReply SVFXPerformanceTool::CreateVFXAsset()
{
	
	
	if (!VFXAsset)
	{
		return FReply::Handled();		
	}
	

	if (!(VFXAsset->IsA(UNiagaraSystem::StaticClass())))
	{
		return FReply::Handled();
	}

	GetCurrentCamera();

	if (!CameraManager)
		return FReply::Handled();
	
	FVector SpawnLocation = CameraManager->GetCameraLocation();
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;

	

	FVector2D ScreenPosition(0.5f, 0.5f);

	MaxParticlesNum = 0;
	MaxGPUTime = 0.0f;
	IsOverload = false;

	// Number of milliseconds the GPU was busy last frame
	const uint32 GPUCycles = RHIGetGPUFrameCycles();
	const double RawGPUFrameTime = FPlatformTime::ToMilliseconds(GPUCycles);
	GPUAverageTime = RawGPUFrameTime;

	ActiveEffects.Empty();

	if (World)
	{
		if (IsScreenSpace)
		{
			for (int Num = 0; Num < EmitterNum; Num++)
			{
				ScreenPosition.X = FMath::RandRange(ScreenPositionRangeX.X, ScreenPositionRangeX.Y);
				ScreenPosition.Y = FMath::RandRange(ScreenPositionRangeY.X, ScreenPositionRangeY.Y);

				float RandomDepth = FMath::RandRange(DepthMin, DepthMax);
	
				if (ScreenAndDepthToWorldSimple(ScreenPosition,RandomDepth,SpawnLocation))
				{
					UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					World,
					VFXAsset,
					SpawnLocation,
					FRotator::ZeroRotator,
					FVector::OneVector,
					true,  // bAutoDestroy
					true,  // bAutoActivate
					ENCPoolMethod::AutoRelease  // 使用对象池
					);

					if (NiagaraComponent)
					{
						ActiveEffects.Add(NiagaraComponent);
					}
				}

				
			}

			
		}
	}

	
	
	
	return FReply::Handled();
}

bool SVFXPerformanceTool::ScreenAndDepthToWorldSimple(const FVector2D& ScreenPosition, float Depth, FVector& OutWorldPosition)
{
	if (PlayerController)
	{
		FVector2D ViewportSize;
		GEngine->GameViewport->GetViewportSize(ViewportSize);

		FVector2D PixelScreenPos = FVector2D(
		ScreenPosition.X * ViewportSize.X,
		ScreenPosition.Y * ViewportSize.Y
		);

		// 首先获取屏幕位置对应的世界射线
		FVector WorldOrigin, WorldDirection;
		if (PlayerController->DeprojectScreenPositionToWorld(PixelScreenPos.X, PixelScreenPos.Y, WorldOrigin, WorldDirection))
		{
			// 根据深度值计算世界坐标
			OutWorldPosition = WorldOrigin + (WorldDirection * Depth);
			return true;
		}
	}
	return false;
}
