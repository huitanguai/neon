#pragma once
#include "NiagaraSystem.h"
#include "PropertyCustomizationHelpers.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

class NEONEDITOR_API SVFXPerformanceTool: public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVFXPerformanceTool) {}		
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// Slate Tick - 每帧调用
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:

	//特效资产选择面板
	TSharedPtr<SObjectPropertyEntryBox>  VFXAssetSelector;

	//选中的特效资产
	TObjectPtr<UNiagaraSystem>  VFXAsset = nullptr;
	
	//输出信息表
	TSharedPtr<STextBlock> StatusText;

	//当前相机
	ACameraActor* CameraActor = nullptr;

	//当前角色
	ACharacter* MainCharacter = nullptr;

	//当前相机管理器
	APlayerCameraManager* CameraManager = nullptr;

	//当前控制器
	APlayerController* PlayerController = nullptr;


	//获取当前角色和相机
	void GetCurrentCamera();


	TArray<UNiagaraComponent*> ActiveEffects;
	
	//生成特效资产
	FReply CreateVFXAsset();

	/**
	 * 使用射线方法通过屏幕坐标和深度计算世界坐标
	 * @param ScreenPosition 屏幕坐标
	 * @param Depth 深度值（距离）
	 * @param OutWorldPosition 输出的世界坐标
	 * @return 转换是否成功
	 */
	bool ScreenAndDepthToWorldSimple(const FVector2D& ScreenPosition, float Depth, FVector& OutWorldPosition);


	//是否生成于相机空间
	bool IsScreenSpace = true;
	
	//生成特效数量
	int EmitterNum = 10;

	float TestTime = 5.0f;

	//屏幕空间参数
	//深度范围
	float DepthMin = 10.0f;
	float DepthMax = 1000.0f;
	//屏幕空间范围
	FVector2D ScreenPositionRangeX = FVector2D(0.0f,1.0f);
	FVector2D ScreenPositionRangeY = FVector2D(0.0f,1.0f);
	
	//世界空间参数
	//半径
	float Radius = 1000.0f;
	//高度
	float HeightMin = 0.0f;
	float HeightMax = 300.0f;
	


	//性能参数
	//最大粒子数量
	int32 MaxParticlesNum = 0;
	//最小帧率
	//最大占用内存
	//最大Overdraw
	//GPU最大时间
	float MaxGPUTime = 0.0f;

	//GPU周期时间阈值
	float BiasThreshold = 1.0f;

	//发射前GPU平均时间
	float GPUAverageTime = 16.0f;
	//是否处于发射状态
	bool IsGenerateVFX = false;

	//性能是否超标
	bool IsOverload = false;
};
