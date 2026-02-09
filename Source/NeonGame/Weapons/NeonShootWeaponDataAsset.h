// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AkAudioEvent.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "NeonWeaponDataAsset.h"
#include "AI/NeonAICommon.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraShakeBase.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonShootWeaponDataAsset.generated.h"

class UNeonRecoilCameraShake;
class UFXSystemAsset;
class UCurveFloat;

/**
 * 远程武器数据配置
 */
UCLASS(BlueprintType, Blueprintable, Category = "Neon|Weapon")
class NEONGAME_API UNeonShootWeaponDataAsset : public UNeonWeaponDataAsset
{
	GENERATED_BODY()
public:
	// 武器名字
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Info")
	FName WeaponName;

	//GunHold退出保持时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|State")
	float GunHoldExitDelayTime = 0.25f;

#pragma region 后坐力
	//------------------------------------后坐力begin-----------------------------------
	//弹性系统类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	ESpringType SpringType = ESpringType::Soft;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	ESpringType SpringType_Rlx = ESpringType::Soft;

	//水平后坐力 取消临界值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Spring")
	float HorizontalRecoilThreshold = 0.1f;

	//腰射水平后坐力 取消临界值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Spring")
	float HorizontalRecoilThreshold_Rlx = 0.1f;

	//射击弹道精度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMax = "1.000000"), meta = (ClampMin = "0.000000"), Category = "Ballistic")
	float ShootingAccuracy = 0.02f;

	//腰射射击弹道精度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMax = "1.000000"), meta = (ClampMin = "0.000000"), Category = "Ballistic")
	float ShootingAccuracy_Rlx = 0.02f;

	//后坐力衰减速率曲线（连续射击次数-衰减速率）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	TObjectPtr<UCurveFloat> RecoilDecayRateCurve = nullptr;

	//后坐力姿态影响系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	TMap<ENeonCharacterState, FRecoilPoseFactor> RecoilPostureImpactMap;

	// 非瞄准状态后坐力散布缩放曲线（瞄准过程-缩放系数）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	TObjectPtr<UCurveFloat>  HipFireRecoilSpreadCurve = nullptr;

	//镜头后坐力是否使用弹簧插值来过度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistic")
	bool bUseVectorSpringForCameraRecoil = false;

	//镜头后坐力弹簧插值配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "bUseVectorSpringForCameraRecoil", EditConditionHides),Category = "Ballistic")
	FNeonSpringConfig CameraRecoilSpringConfig;
	
	//镜头后坐力弹簧插值配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "bUseVectorSpringForCameraRecoil", EditConditionHides),Category = "Ballistic")
	FNeonSpringConfig CameraRecoverySpringConfig;

	//镜头后坐力是否通过停火状态触发回弹(若否 则是等待上抬完成再触发回弹)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistic")
	bool bCameraRecoilRecoveryByStopFire = true;

	//后坐力模式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	ERecoilType RecoilType = ERecoilType::Soft;

	//后坐力单次Pitch最大累计上抬量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	float MaxRecoilSumY = 20.f;

	//腰射后坐力单次Pitch最大累计上抬量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Recoil")
	float MaxRecoilSumY_Rlx = 20.f;	

	// 武器弹道标识
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Ballistic")
	FName WeaponBallisticID;

	// 腰射武器弹道标识
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Ballistic")
	FName WeaponBallisticID_Rlx;
	
	//自动递增子弹计数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic")
	bool bAutoIncrementBulletCount = false;

	//腰射自动递增子弹计数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic")
	bool bAutoIncrementBulletCount_Rlx = false;

	// 瞄准状态最大散布值（大于 0.0 有效）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Recoil|Factor")
	float AimedMaxSpread = 0.0f;

	// 非瞄准状态最大散布值（大于 0.0 有效）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Recoil|Factor")
	float HipFireMaxSpread = 0.0f;

	// 瞄准状态散布系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Recoil|Factor")
	float AimSpreadScale = 1.0f;

	//后坐力响应速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.000000"), Category = "Ballistic|Recoil")
	float RecoilResponseSpeed = 7.5f;

	//腰射后坐力响应速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.000000"), Category = "Ballistic|Recoil")
	float RecoilResponseSpeed_Rlx = 7.5f;

	//弹性系统冷却时长
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), meta = (EditCondition = "SpringType == ESpringType::Soft || SpringType == ESpringType::Hard"), Category = "Ballistic|Spring")
	float RecoilSystemCooldown = 0.1f;

	//弹性系统冷却时长
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), meta = (EditCondition = "SpringType == ESpringType::Soft || SpringType == ESpringType::Hard"), Category = "Ballistic|Spring")
	float RecoilSystemCooldown_Rlx = 0.1f;

	//弹性系统压力系数 X+Y
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.000000"), Category = "Ballistic|Spring")
	FVector2D RecoilPressureFactor = FVector2D( 10.0f, 10.0f);

	//腰射弹性系统压力系数 X+Y
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.000000"), Category = "Ballistic|Spring")
	FVector2D RecoilPressureFactor_Rlx = FVector2D( 10.0f, 10.0f);

	//弹性系统X轴压力限制
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	FVector2D RecoilPressureLimitX = FVector2D( 1.0f, 20.0f);

	//腰射弹性系统X轴压力限制
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	FVector2D RecoilPressureLimitX_Rlx = FVector2D( 1.0f, 20.0f);
	
	//弹性系统Y轴压力限制
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	FVector2D RecoilPressureLimitY = FVector2D( 1.0f, 20.0f);

	//腰射弹性系统Y轴压力限制
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|Spring")
	FVector2D RecoilPressureLimitY_Rlx = FVector2D( 1.0f, 20.0f);

	//后坐力衰减延迟
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Recoil|Bullet")
	float RecoilDecayDelay = 0.1f;

	////后坐力重置延迟以及清除下标
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.000000"), Category = "Ballistic|Recoil|Bullet")
	float RecoilResetDelay = 0.3f;

	//旋转原点偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGun")
	FVector RotationOffset = FVector::ZeroVector;

	// 界定idle状态的速度阈值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RealGun")
	float IdleSpeedThreshold = 6.f;

	//真枪 -- 是否使用程序动画后坐力配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|RealGun|Recoil")
	bool bUseRealGunRecoil = false;
	
	//真枪 -- 后坐力配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistic|RealGun|Recoil")
	FRealGunRecoilConfig RealGunRecoilConfig;

	//真枪 -- 呼吸动画曲线配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealGun|ProgramAnimation")
	FBreathCurveConfig BreathCurveConfig;

	//真枪 -- 移动叠加呼吸动画曲线配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealGun|ProgramAnimation")
	FBreathCurveConfig MoveAdditiveBreathCurveConfig;

	//真枪 -- 枪摆弹簧配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RealGun|ProgramAnimation")
	FGunSwayConfig GunSwayConfig;	
	//------------------------------------后坐力begin-----------------------------------
#pragma endregion 

#pragma region 子弹
	//------------------------------------子弹begin-----------------------------------
	//当前武器使用的子弹类型,用于补子弹的时候去判断去拿哪种类型的子弹盒子
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	ENeonWeaponBulletType WeaponBulletType = ENeonWeaponBulletType::Light;

	//是否开启射击差时补偿
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	bool bShootCompensation = true;
	
	//首帧子弹是否跳过更新
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	bool JumpCreateFrameTick = true;
	//一次射击射出的实体子弹
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	int32 OnceShootBulletCount = 1;
	//一次射击消耗的背包子弹数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	int32 OnceShootCost = 1;

	//开火粒子Socket名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	FName FireSocketName = TEXT("Muzzle");

	//IkHand Socket名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	FName IkHandSocketName = TEXT("ik_hand_gun");

	//开火散热烟雾粒子Socket名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	FName FireSmokeSocketName = TEXT("Smoke");

	//开火弹壳Socket名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	FName ShellEjectSocketName = TEXT("ShellEject");

	//是否启用首发不散射
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	bool bUseDontSpreadInFirstShoot = true;

	//是否使用传统散射
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	bool bUseBulletTraditionalSpread = false;
	
	 //传统散射角度
	 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	 float BulletSpreadAngle = 0.0f;

	//Aim状态传统散射角度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float AimBulletSpreadAngle = 0.0f;

	//传统散射圆形分布曲线
	 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	 TObjectPtr<UCurveFloat> BulletShotSpreadAngle_CircleCurve = nullptr;

	//传统散射随机半径曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	TObjectPtr<UCurveFloat> BulletShotSpreadAngle_RadialCurve = nullptr;

	//传统散射随机采样点数(数字越大曲线越平滑，性能开销越高)
	UPROPERTY(EditAnywhere, BlueprintReadOnly,meta = (ClampMax = "16"), meta = (ClampMin = "1"), Category = "Bullet")
	int32 BulletShotSpreadAngle_SerperateNum = 16;

	//子弹发射速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float BulletLaunchSpeed = 10.0f;

	//子弹过热时的发射速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Heat")
	float BulletLaunchSpeedWhenHeatOver = 10.0f;

	//子弹速度随飞行距离速度衰减曲线
	UPROPERTY(EditDefaultsOnly, Category = "Bullet")
	TObjectPtr<UCurveFloat> VelocityFalloffCurve;
	
	//子弹伤害随飞行距离衰减曲线
	UPROPERTY(EditDefaultsOnly, Category = "Bullet")
	TObjectPtr<UCurveFloat> DamageFalloffCurve;
	
	//子弹重力系数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float BulletGravityScale = 1.0f;
	
	//子弹特效插值时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet")
	float BulletEffectLerpTime = 2.0f;

	//子弹最大飞行距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet")
	float BulletMaxFlyDistance = 2000000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet")
	float TrackBulletEffectRemoveLength = 0.f;

	//子弹半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet")
	float BulletRadius = 0.0f;

	//跳弹最大飞行距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float JumpBulletMaxFlyDistance = 200000.0f;

	//跳弹最大弹跳次数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	int32 JumpBulletJumpCount = 1;

	//跳弹起始初速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float JumpBulletStartSpeed = 6000.0f;

	//跳弹子弹特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	TObjectPtr<UFXSystemAsset> JumpBulletTraceLineFx;
	
	//跳弹Hit特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	TObjectPtr<UFXSystemAsset> JumpBulletHitFx;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float JumpBulletHitFxLifeTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float JumpBulletHitFxDelayReleaseTime = 2.0f;
	
	//Block Hit特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	TObjectPtr<UFXSystemAsset> BlockBulletHitFx;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float BlockBulletHitFxLifeTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float BlockBulletHitFxDelayReleaseTime = 2.0f;
	
	//跳弹UI停留时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float JumpBulletIconStayTime = 1.f;
	
	//Block弹 UI停留时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Jump Bullet")
	float BlockBulletIconStayTime = 1.f;;
	
	//子弹拖尾特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	TObjectPtr<UFXSystemAsset> BulletTailFx;

	//子弹3P拖尾特效(若没配就用1P的)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	TObjectPtr<UFXSystemAsset> BulletTailFx_3P;

	//是否是延迟激光划线特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	bool bDelayTraceLaserTailFX = false;

	//延迟激光划线特效是否默认粘枪口
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	bool bDelayTraceIsAttachToMuzzle = true;

	// 延迟激光划线特效终点参数名
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	FName DelayTraceLaserTailFXEndParamName = TEXT("BeamEndLocation");

	// 延迟激光划线特效粗细参数名
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	FName DelayTraceLaserTailFXWidthParamName = TEXT("Width");
	
	//延迟激光划线特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	float DelayTraceLaserTailFXLifeTime = 2.0f;

	//延迟激光挂载偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	FVector DelayTraceLaserTailFXOffset = FVector::ZeroVector;

	//子弹拖尾特效回收Delay时间(Delay的区别在于 Delay是执行 Deactive 不Delay执行DeactivateImmediate),击中物体的话会立马回收，这个时间不会生效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	float BulletTailFxDelayDeactiveTime = 0.f;

	//当击中点小于多少距离的时候不生成子弹拖尾特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	float BulletTailFxMinDistance = 200.f;
	
	//子弹拖尾特效是否延迟一帧回收
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Effect")
	bool bIsBulletTailFxDelayOneFrameRemove = false;

	//子弹枪口特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	TObjectPtr<UFXSystemAsset> NeonFireMuzzleFlashFX;
	//子弹枪口特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	float NeonFireMuzzleFlashFXLifeTime = 5.0f;

	//子弹散热烟雾特效  特殊枪应该才需要，普通的就跟枪口挂一起
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	TObjectPtr<UFXSystemAsset> NeonFireSmokeFX;
	//子弹枪口特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	float NeonFireSmokeFXLifeTime = 5.0f;
	
	//子弹弹壳特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	TObjectPtr<UFXSystemAsset> NeonBulletShellEjectFX;
	//子弹弹壳特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	float NeonBulletShellEjectFXLifeTime = 5.0f;
	//子弹弹壳Mesh
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	TObjectPtr<UStaticMesh> NeonBulletShellMesh;
	//子弹弹壳Mesh NiagaraSocketName
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	FName NeonBulletShellEjectFXNiagaraMeshSocketName = TEXT("User.ShellEjectStaticMesh");
	//子弹弹壳Trigger NiagaraSocketName
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	FName NeonBulletShellEjectFXNiagaraTriggerSocketName = TEXT("User.Trigger");

	//子弹额外击中特效槽，用于Buff等其它需要再拓展一个击中特效的地方
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<UFXSystemAsset> AdditionalHitFX;
	//子弹弹壳特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect")
	float AdditionalHitFXLifeTime = 1.0f;

	//子弹音效State类型
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	FString BulletTypeSurfaceStateName = TEXT("bullet");

	//子弹分裂音效State类型
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	FString BulletTypeSplitStateName = TEXT("bullet");
	
	//子弹音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletShootSound = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletShootSound_3P = nullptr;
	//子弹连续射击音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletContinueShootSound = nullptr;
	//子弹连续射击音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletContinueShootSound_3P = nullptr;
	//子弹连续射击停止音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletContinueShootStopSound = nullptr;
	//子弹无弹无备弹射击音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonEmptyBulletShootSound = nullptr;
	
	//开火Trace起点选择
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Camera")
	EFireTraceStartType FireTraceType = EFireTraceStartType::FirePos;

	//开火Dir方向计算规则选择
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Camera")
	EFireTraceDirType FireTraceDirType = EFireTraceDirType::Extensionline;

	//延长线算法枪口方向偏移量
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Camera",meta = (EditCondition = "FireTraceDirType == EFireTraceDirType::Extensionline", EditConditionHides))
	float FireTraceDirTypeExtensionLineLength = 11000.f;

	//开火起点EyeHeight偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Camera",meta = (EditCondition = "FireTraceType == EFireTraceStartType::EyeHeight", EditConditionHides))
	float FireTraceEyeHeightOffset = 0.f;

	//开火枪械动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开火枪械动画"))
	TObjectPtr<UAnimMontage> FireOnceShootGunMontage = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation", meta = (DisplayName = "是否根据子弹数更新开火动画位置"))
	bool bUpdateFireGunMontagePosByBulletNum = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "枪械动画选择表"))
	TObjectPtr<UChooserTable> WeaponMontageChooser;
	
	//单发开火动画权重
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation" ,meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0",DisplayName = "单发开火动画权重"))
	float FireOnceShootMontageWeight = 1.0f;
	
	//连发开火动画权重
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0",DisplayName = "连发开火动画权重"))
	float FireContinueShootMontageWeight = 1.0f;

	//连发开火动画权重和播放速率过度速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "连发开火动画权重和播放速率过度速率"))
	float FireContinueShootMontageWeightLerpSpeed = 10.f;
	
	//开火动画end阶段衔接呼吸触发概率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开火动画end阶段衔接呼吸触发概率"))
	float FireEndBreathHappenRate = 0.3f;
	
	//开火动画end阶段衔接呼吸动画开始进度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开火动画end阶段衔接呼吸动画开始进度"))
	FNeonWeaponRandomRange StartFireEndBreathRandomProgress;
	
	//开火后坐力随机权重56
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开火后坐力随机权重"))
	FNeonWeaponRandomRange FireKickBackRandomWeight;

	//开枪枪口随机轨迹权重
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开枪枪口随机轨迹权重"))
	FNeonWeaponRandomRange FireSwayRandomWeight;

	//进入后坐力速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "进入后坐力速率"))
	float EnterKickBackRate = 1.0f;

	//退出后坐力速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "退出后坐力速率"))
	float OutKickBackRate = 1.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|KickbackOscillation",meta = (ClampMin = "0.0", ClampMax = "2.0", UIMin = "0.0", UIMax = "2.0",DisplayName = "后坐力开始震荡百分比"))
	float OscillationStartPercent = 5.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|KickbackOscillation",meta = (DisplayName = "后坐力震荡速度"))
	float OscillationSpeed = 5.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|KickbackOscillation",meta = (DisplayName = "后坐力震荡范围"))
	float MaxOscillationOffset = 0.2f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|KickbackOscillation",meta = (DisplayName = "后坐力随机扰动强度"))
	float RandomSpeedVariation  = 0.1f;

	//开火枪口摆动速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "开火枪口摆动速率"))
	float FireSwayRate = 1.0f;
	
	//后坐力步进
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0",DisplayName = "后坐力步进"))
	float FireKickBackStepAddWeight = 1.0f;

	//后坐力回退
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0",DisplayName = "后坐力回退"))
	float FireKickBackStepOutWeight  = 1.0f;
	
	//换弹动画Rate
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float ReloadMontageRate = 1.0f;

	//泵动换弹起始动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	TObjectPtr<UAnimMontage> PumpReloadStartMontage = nullptr;

	//泵动换弹起始动画Rate
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadStartMontageRate = 1.0f;

	//泵动换弹起始动画逻辑等待时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadWaitStartMontageTime = 0.5f;

	//泵动换弹Loop动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	TObjectPtr<UAnimMontage> PumpReloadLoopMontage = nullptr;

	//泵动换弹Loop动画Rate
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadLoopMontageRate = 1.0f;

	//泵动换弹Loop动画逻辑等待时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadWaitLoopMontageTime = 0.5f;

	//泵动换弹End动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	TObjectPtr<UAnimMontage> PumpReloadEndMontage = nullptr;

	//泵动换弹End动画Rate
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadEndMontageRate = 1.0f;

	//泵动换弹End动画逻辑等待时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Reload")
	float PumpReloadWaitEndMontageTime = 0.5f;

	//单发到连发过度态kickback最大叠加时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation",meta = (DisplayName = "单发到连发过度态kickback最大叠加时间"))
	float SingleShootKickBackAddTime = 0.05f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation")
	FName FireStartMontageSectionName = TEXT("Start");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation")
	FName FireContinueMontageSectionName = TEXT("Loop");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation")
	FName FireEndMontageSectionName = TEXT("End");

	//模拟端是否TriggerKickBack动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Animation|Network")
	bool SimulateTurnOnKickBackAnimation = false;

	//放下枪的lookat混出时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire",meta = (ClampMin = "0.1"))
	float PivotFireDelay = 0.2f;

	//面向-lookat角度=0时的非靶向第一次开火间隔
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire",meta = (ClampMin = "0.1"))
	float PivotFireDelayMin = 0.1f;
	//面向角度-lookat角度=180时的非靶向第一次开火间隔
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire",meta = (ClampMin = "0.1"))
	float PivotFireDelayMax = 0.25f;
	//开火间隔（射速）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire")
	float FireInterVal = 0.1f;

	//过热时的开火间隔（射速）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Fire|Heat")
	float FireInterValWhenHeatOver = 10.0f;

	//是否是单发枪
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire")
	bool bIsSingleShootGun = false;

	//单发枪每次可以触发几次开火
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire",meta = (EditCondition = "bIsSingleShootGun", EditConditionHides))
	int32 SingleShootCanShootCount = 1;
	
	//是否是单点连发枪
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire")
	bool bIsOnePressSingleShootGun = false;

	//单点连发枪每次按压可以触发几次开火
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire",meta = (EditCondition = "bIsOnePressSingleShootGun", EditConditionHides))
	int32 OnePressSingleShootCanShootCount = 3;

	//是否是移动后坐力枪
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|MoveRecoil")
	bool bIsMoveRecoil = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|MoveRecoil",meta = (EditCondition = "bIsMoveRecoil", EditConditionHides))
	float MoveRecoilForce = 1000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|MoveRecoil",meta = (EditCondition = "bIsMoveRecoil", EditConditionHides))
	float MoveRecoilAdjustUpperForce = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|MoveRecoil",meta = (EditCondition = "bIsMoveRecoil", EditConditionHides))
	float OnceSimulationTime = 1.0f;
	
	//-----------是否为锁敌------------
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Taser")
	bool bIsTaser = false;

	//锁敌的距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Taser",meta = (EditCondition = "bIsTaser", EditConditionHides))
	float FireSectorRadius = 0.f;

	//开启锁敌后，不锁敌直接射出的子弹个数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Taser",meta = (EditCondition = "bIsTaser", EditConditionHides))
	int32 FireDontTaserBulletCount = 0.f;	
	
	//锁敌的角度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Taser",meta = (EditCondition = "bIsTaser", EditConditionHides))
	float FireSectorHalfAngleDeg = 0.f;
	

	//----------锁敌 end---------------
	
	//是否是蓄力枪
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile")
	bool bIsStockpile = false;

	//蓄力枪总进度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileMaxValue = 100.f;
	
	//蓄力枪过载自爆值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileBoomValue = 150.f;
	
	//蓄力枪阈值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileThroldValue = 80.f;

	//达到阈值后是否自动发射
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	bool ReachStockpileThroldAutoFire = false;
	
	//蓄力枪速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockplieSpeed = 80.f;

	//蓄力枪超过Throld后的速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockplieOverMaxSpeed = 80.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileCheckDiff = 20.f;
	
	//蓄力枪口开始特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	TObjectPtr<UFXSystemAsset> StockplieStartFX;

	//蓄力枪口开始特效偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FVector StockplieStartFXOffsetLocation = FVector::ZeroVector;
	
	//蓄力枪口开始特效旋转偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FRotator StockplieStartFXOffsetRotation = FRotator(0.f,0.f,-90.f);

	//蓄力枪口特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	TObjectPtr<UFXSystemAsset> StockplieFX;

	//蓄力枪口特效偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FVector StockplieFXOffsetLocation = FVector::ZeroVector;
	
	//蓄力枪口特效旋转偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FRotator StockplieFXOffsetRotation = FRotator(0.f,0.f,-90.f);

	//蓄力枪口特效尺寸参数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FName StockplieFXParamName = TEXT("Scale");

	//蓄力枪口特效颜色参数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FName StockplieFXColorParamName = TEXT("Linear Color");
	
	//蓄力枪口特效蓄力阈值前
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FLinearColor StockplieFXStartColor = FLinearColor::Yellow;

	//蓄力枪口特效蓄力阈值 - 最大值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FLinearColor StockplieFXStandardColor = FLinearColor::Blue;

	//蓄力枪口特效蓄力最大值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FLinearColor StockplieFXMaxColor = FLinearColor::White;

	//蓄力枪口特效蓄力爆炸值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	FLinearColor StockplieFXBoomColor = FLinearColor::Red;

	//蓄力枪口特效尺寸最大值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	float StockplieFXScaleMax = 10.f;

	//蓄力枪口特效尺寸最小值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Effect|Stockpile")
	float StockplieFXScaleMin = 1.f;

	//蓄力炸膛特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	TObjectPtr<UFXSystemAsset> StockplieBoomFX;

	//蓄力炸膛特效偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FVector StockplieBoomFXOffsetLocation = FVector::ZeroVector;
	
	//蓄力炸膛特效偏移旋转偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	FRotator StockplieBoomFXOffsetRotation = FRotator(0.f,0.f,0.f);
	
	//蓄力炸膛生命周期
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Fire|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockplieBoomFXLifeTime = 5.0f;

	//开始蓄力音效Event
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound|Stockpile")
	TObjectPtr<UAkAudioEvent> StartStockpileSoundEvent = nullptr;

	//停止蓄力音效Event
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound|Stockpile")
	TObjectPtr<UAkAudioEvent> StopStockpileSoundEvent = nullptr;

	//蓄力MAX(即过载)音效Event
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound|Stockpile")
	TObjectPtr<UAkAudioEvent> StockpileMaxSoundEvent = nullptr;

	//蓄力炸膛音效Event
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound|Stockpile")
	TObjectPtr<UAkAudioEvent> StockpileBoomSoundEvent = nullptr;

	//蓄力未达到阈值无法开火就停止蓄力的音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound|Stockpile")
	TObjectPtr<UAkAudioEvent> StockpileCantFireStopSoundEvent = nullptr;

	//蓄力炸膛炸伤自己额外伤害系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockplieBoomSelfDamageRate = 0.5f;

	//蓄力炸膛炸伤自己的冲量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockplieBoomSelfHitVal = 700.f;

	//蓄力达到max的时候额外的AttackVal
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	int32 StockplieMaxHitAttackLevel = 7;

	//蓄力伤害曲线
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	TObjectPtr<UCurveFloat> StockplieDamageCurve = nullptr;
	
	//蓄力子弹半径最大尺寸
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage|Stockpile",meta = (EditCondition = "bIsStockpile", EditConditionHides))
	float StockpileBulletMaxRadius = 0.0f;

	// 单发开火瞄准时相机震动
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera")
	TSubclassOf<UCameraShakeBase> NeonStockpileCameraShake = nullptr;

	
	//换弹装填进子弹的时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Reload")
	float ReloadMagInTime = 0.5f;
	
	//换弹持续时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Reload")
	float ReloadTime = 2.0f;

	//武器子弹3DUI位置插槽
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|UI")
	FName Bullet3DUIFireSocket = TEXT("Gunuisocket");

	//折叠武器子弹3D UI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|UI")
	bool bCollapse3DUI = false;

	//模拟端清理开火状态的容差时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Network")
	float SimulateFireStateCheckTimeThreshold = 0.1f;

	//模拟端大于第几发开始触发FireSway动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Network")
	int32 SimulateFireSwayTriggerStartCount =1;

	//开火热力总值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Heat")
	float FireHeatMax = 100.f;
	
	//每枪叠加的热量值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Heat")
	float FireAddHeatValue = 0.f;

	//热量衰减值 /
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Heat")
	float AttenuationHeatValue = 5.f;
	
	//热量开始衰减缓冲时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Heat")
	float FireHeatValueStartAttenuationTime = 10.f;

	//穿透次数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Penetrate")
	int32 BulletPenetrateCount = 0;

	//穿透伤害衰减系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Penetrate")
	float BulletPerPenetrateDamageDiscount = 0.f;

	//武器穿透抵消层数查询表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Penetrate")
	TMap<ENeonMonsterSizeType,int32> MonsterPenetrateMap;

	//武器穿透玩家抵消层数查询
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Penetrate")
	int32 PlayerPenetrateCount = 1;

	//子弹能否分裂
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Split")
	bool bIsSplit = false;
	
	//子弹分裂数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split")
	int32 SplitCount = 1;

	//子弹分裂射击速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split")
	float SplitLaunchSpeed = 10000.f;

	//子弹分裂墙面反射最小角度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split")
	float SplitReflectMinAngle = 30.f;

	//子弹分裂墙面反射最大角度
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split")
	float SplitReflectMaxAngle = 80.f;
	
	//子弹分裂伤害加乘系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split")
	float SplitDamageMultipler = 1.f;

	//母弹分裂时的分裂特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bIsSplit", EditConditionHides),Category = "Bullet|Split|Effects")
	TObjectPtr<UFXSystemAsset> SplitFX;
	
	//母弹分裂时的分裂特效生命周期
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bIsSplit", EditConditionHides),Category = "Bullet|Split|Effects")
	float SplitFXLifeTime = 1.0f;

	//母弹分裂时的分裂音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletSplitSound = nullptr;
	
	//分裂子弹额外击中特效槽
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bIsSplit", EditConditionHides),Category = "Bullet|Split|Effects")
	TObjectPtr<UFXSystemAsset> SplitAdditionalHitFX;
	
	///分裂子弹额外击中特效最大回收时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite,meta = (EditCondition = "bIsSplit", EditConditionHides), Category = "Bullet|Split|Effect")
	float SplitAdditionalHitFXLifeTime = 1.0f;

	//开火起点延伸防穿墙检测距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float FireStartRevertDetectDistance = 50.f;

	//开火起点正向防穿墙检测距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float FireStartForwardDetectDistance = 100.f;

	//子弹跟枪的夹角超过多少角度的时候，子弹基础方向取枪口方向
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire")
	float FireDirFromGunAngle = 0.f;

	//当射击方向从枪口方向回到摄像机方向需要的过渡时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Fire")
	float GunDirLerpToCameraDirTime = 0.5f;

	//单子弹是否支持范围伤害
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet|Damage")
	bool bCanDamageMulti = false;
	
	// 范围伤害tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Damage")
	FGameplayTag DamageMultiTypeTag;
	
	// 范围伤害GID
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|Damage")
    FName DamageMultiGID = NAME_None;
	//------------------------------------子弹begin-----------------------------------
#pragma endregion

#pragma region 准心
	//准心默认半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairDefaultRadius = 25.0f;

	//准心扩散速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairIncreaseSpeed = 15.0f;

	//准心衰减速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairDecreaseSpeed = 10.0f;

	//准心最大半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairMaxRadius = 50.0f;

	//瞄准状态准心默认半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float AimCrossHairDefaultRadius = 25.0f;

	//瞄准状态准心扩散速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float AimCrossHairIncreaseSpeed = 15.0f;

	//瞄准状态准心衰减速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float AimCrossHairDecreaseSpeed = 10.0f;

	//瞄准状态准心最大半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float AimCrossHairMaxRadius = 50.0f;

	//准心根据状态变化所改变的系数,注意:同时只会生效一个状态
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	TMap<ENeonCharacterState,float> CrossHairStateRateMap;

	//准心根据状态变化系数lerp速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairStateRateLerpSpeed = 5.0f;
	
	//准心适配子弹预测落点位置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	bool CrossHairAdjustBulletPredictLocation = false;

	//准心持续适配子弹发射起始方向击中位置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	bool CrossHairAdjustBulletStartShootDirHitLocation = false;

	//准心适配子弹预测落点位置是否只跳动TargetDot
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "CrossHairAdjustBulletPredictLocation", EditConditionHides),Category = "CrossHair")
	bool bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot = true;

	//准心适配子弹预测落点位置的时候腰射是否隐藏中心点并且不跳动
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "CrossHairAdjustBulletPredictLocation", EditConditionHides),Category = "CrossHair")
	bool CrossHairAdjustBulletPredictLocationNoAimSpecialLogic = false;

	//准心适配跳动过度时间
	UPROPERTY(EditDefaultsOnly, Category="CrossHair", meta=(ClampMin="0.0"))
	float CrossHairPositionLerpTime = 0.0f; // 单位:秒

	//准心适配子弹预测落点位置最大偏移时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float CrossHairAdjustBulletPredictLocationMaxHoldTime = 1.0;

	//非Aim状态是否隐藏准心
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	bool bHiddenCrossHairWithOutAim = true;

	//产生扩张瞬时pitch阈值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float InputBiggerPitchThreshold = 999.f;

	//pitch扩张部分的转换率
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float InputBiggerPitchRate = 1.0f;

	//产生扩张瞬时yaw阈值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float InputBiggerYawThreshold = 999.f;

	//yaw扩张部分的转换率
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float InputBiggerYawRate = 1.0f;

	//扩张回弹速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float BiggerRecoverySpeed = 1.0f;
	
	//输入最大扩张半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float InputBiggersMaxAddRaidus = 100.f;

	//移动额外增加的半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float MoveExtraAddRadius = 0.0f;

	//移动额外增加的半径的过度速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float MoveExtraAddRadiusLerpSpeed = 1.0f;

	//开火额外增加的半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float FireExtraAddRadius = 0.0f;

	//开火额外增加的半径的过度速率
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float FireExtraAddRadiusLerpSpeed = 1.0f;

	//射击额外增加的开火状态Hold时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float FireStateExtraAddTime = 0.f;

	//准心半径是否需要cover圆圈
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	bool bEnsureRadiusCoversTargetDot = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float EnsureRadiusCoversMargin = 2.0f;

	//准心半径Cover圆圈最大能达到的半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CrossHair")
	float EnsureRadiusCoversMaxRadius = 1200.0f;
#pragma endregion

#pragma region AimOffset
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableAimOffsetMapping = false;

	/** Curve for mapping pitch to yaw value */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset,
		meta = (EditCondition = "bEnableAimOffsetMapping", EditConditionHides))
	TObjectPtr<UCurveFloat> PitchToYawCurve;

	/** Curve for mapping pitch to pitch value */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset,
		meta = (EditCondition = "bEnableAimOffsetMapping", EditConditionHides))
	TObjectPtr<UCurveFloat> PitchToPitchCurve;

	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bEnableLookAt = false;

	/** Minimum distance (in cm) from camera to look-at point. If hit point is closer than this, use trace end point instead */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableLookAt", EditConditionHides))
	float LookAtMinDistance = 1500.f;

	//枪械射线最远距离因为现有射击系统关系也得用该值
	/** Look-at trace distance from camera position */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableLookAt", EditConditionHides))
	float LookAtTraceDistance = 20000.f;
	
	/** Look-at trace distance from camera position */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableLookAt", EditConditionHides))
	float LookAtInterpSpeed = 15.f;

	/** Look-at trace distance from camera position */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableLookAt", EditConditionHides))
	float LookAtClamp = 20.f;

	/** Look-at Rotate Pivot Offset */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bEnableLookAt", EditConditionHides))
	FVector LookAtPivotOffset = FVector::ZeroVector;
	
	//AO Related Section
	/**Limit Pitch Angle*/
	UPROPERTY(EditDefaultsOnly,Category=AimOffset)
	float MaxPitchAngle = 90.f;
	UPROPERTY(EditDefaultsOnly,Category=AimOffset)
	float MinPitchAngle = -90.f;

	/** Primary weapon socket name for AO calculation in AIM state (AnimInstance will fallback to Eye if socket doesn't exist) */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	FName WeaponAOSocketName = TEXT("AOSocket");

	UPROPERTY(EditDefaultsOnly, Category = AimOffset)
	bool bADSEnableAO = false;

	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO",EditConditionHides,ClampMin = "1.0", ClampMax = "100.0", UIMin = "1.0", UIMax = "100.0"))
	float ADSAOSpeed = 10.0f;

	/** Use spring damper for ADS AO interpolation (more natural, physics-based motion) */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO", EditConditionHides))
	bool bUseSpringDamperForADSAO = false;

	/** Spring smoothing time for ADS AO (larger = slower, more spring-like response with inertia) */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO && bUseSpringDamperForADSAO", EditConditionHides, ClampMin = "0.01", ClampMax = "5.0", UIMin = "0.01", UIMax = "5.0"))
	float ADSAOSpringSmoothingTime = 0.3f;

	/** Spring damping ratio for ADS AO - Lower = more spring bounce (0.1-0.3 = strong bounce, 0.5-0.7 = medium, 1.0 = no bounce) */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO && bUseSpringDamperForADSAO", EditConditionHides, ClampMin = "0.01", ClampMax = "10.0", UIMin = "0.01", UIMax = "10.0"))
	float ADSAOSpringDampingRatio = 0.3f;

	/** 角色Yaw（偏航角）旋转速率曲线 - 根据剩余角度差动态调整CMC旋转速度（X轴=剩余角度/度，Y轴=速度缩放系数）。角度差大时返回大值实现快速追转，角度差小时返回小值实现精细调整 */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO", EditConditionHides))
	TObjectPtr<UCurveFloat> ADSActorRotationSpeedCurve = nullptr;

	/** 是否启用延迟LookAt- 启用后LookAt点会平滑跟随目标点，产生轻微滞后感，让枪口移动更有重量感 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = AimOffset,meta = (EditCondition = "bADSEnableAO", EditConditionHides))
	bool bEnableDelayedLookAt = false;

	/** 延迟跟随的插值速度（越小越有拖拽感）- 控制DelayedLookAtPoint追随LookAtPoint的速度，数值越小滞后感越强（建议范围：3.0-10.0） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = AimOffset, meta =(EditCondition = "bADSEnableAO", EditConditionHides, ClampMin = "1.0", ClampMax = "100.0", UIMin = "1.0", UIMax = "100.0"))
	float DelayedLookAtInterpSpeed = 5.0f;
	
	/** 旋转模式改变时快速插值持续时间（秒）- 当角色旋转模式切换时，AO在这段时间内使用加速速度快速追上方向，以避免枪口指向滑动问题 */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO", EditConditionHides, ClampMin = "0.1", ClampMax = "5.0", UIMin = "0.1", UIMax = "5.0"))
	float RotationModeChangeFastInterpTime = 1.0f;

	/** 旋转模式改变时AO速度曲线 - 根据剩余角度差(X轴=角度/度,范围0-240)动态调整AO速度倍率(Y轴=速度倍率)。推荐配置：角度差大时返回大倍率(如180°→6.0x)实现快速追转，角度差小时返回小倍率(如10°→1.0x)实现精细调整 */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO", EditConditionHides))
	TObjectPtr<UCurveFloat> RotationModeChangeAOSpeedCurve = nullptr;
	
	/** AO指向微调偏移（度）- 用于微调不同武器的AO指向，使枪口精确对准屏幕中心。X为Yaw偏移，Y为Pitch偏移，默认(0,0)无偏移 */
	UPROPERTY(EditDefaultsOnly, Category = AimOffset, meta = (EditCondition = "bADSEnableAO", EditConditionHides, ClampMin = "-10.0", ClampMax = "10.0", UIMin = "-10.0", UIMax = "10.0"))
	FVector2D AOTargetingOffset = FVector2D::ZeroVector;

#pragma endregion

#pragma region Camera
	// 单发开火相机震动
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera")
	TSubclassOf<UCameraShakeBase> NeonSingleRecoilCameraShake = nullptr;
	
	// 单发开火瞄准时相机震动
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera")
	TSubclassOf<UCameraShakeBase> NeonSingleRecoilAimingCameraShake = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TArray<TSubclassOf<UCameraShakeBase>> NeonMultiRecoilCameraShakes;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TArray<TSubclassOf<UCameraShakeBase>> NeonMultiRecoilAimingCameraShakes;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float MultiRecoilScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float MultiRecoilAimingScale = 1.f;
	
#pragma endregion

#pragma region	segment fire
	//分段射击开关
	UPROPERTY(EditDefaultsOnly, Category = "Fire|Segment")
	bool bSegmentFire = false;
	
	//分段射击次数
	UPROPERTY(EditDefaultsOnly, Category = "Fire|Segment")
	int32 SegmentFireCount = 2;

	//分段射击间隔 TODO:出伤间隔作弊校验
	UPROPERTY(EditDefaultsOnly, Category = "Fire|Segment")
	float SegmentFireInnerInterval = 0.02f;
#pragma endregion
};
