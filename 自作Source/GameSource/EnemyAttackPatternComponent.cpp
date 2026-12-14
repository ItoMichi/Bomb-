#include "Components/EnemyAttackPatternComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

namespace
{
	constexpr float MinimumTimerDelay = 0.001f;
}

UEnemyAttackPatternComponent::UEnemyAttackPatternComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UEnemyAttackPatternComponent::StartPattern(AActor* TargetActor, const FEnemyAttackPatternSettings& NewSettings)
{
	if (bIsEndingPlay || !IsValid(TargetActor) || !GetWorld()) {return false;}

	//再入時は中断
	const uint32 ExpectedExecutionId = ExecutionId + 1;
	StopPattern();
	if (bIsEndingPlay || ExecutionId != ExpectedExecutionId || !IsValid(TargetActor)) {return false;}

	Settings = NewSettings;
	AttackTarget = TargetActor;
	bIsRunning = true;

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();

	if (Settings.StraightInterval > 0.0f)
	{
		TimerManager.SetTimer(StraightTimerHandle, this, &UEnemyAttackPatternComponent::FireStraightShot, FMath::Max(Settings.StraightWindupTime, MinimumTimerDelay), false);
	}

	if (Settings.PredictiveInterval > 0.0f)
	{
		TimerManager.SetTimer(PredictiveTimerHandle, this, &UEnemyAttackPatternComponent::FirePredictiveShot, FMath::Max(Settings.PredictiveWindupTime, MinimumTimerDelay), false);
	}

	if (Settings.HomingInterval > 0.0f)
	{
		TimerManager.SetTimer(HomingCycleTimerHandle, this, &UEnemyAttackPatternComponent::BeginHomingBurst, FMath::Max(Settings.HomingWindupTime, MinimumTimerDelay), false);
	}

	return true;
}

void UEnemyAttackPatternComponent::StopPattern()
{
	const bool bWasRunning = bIsRunning;
	bIsRunning = false;
	++ExecutionId;
	RemainingHomingShots = 0;
	AttackTarget.Reset();

	UWorld* World = GetWorld();
	if (World)
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(StraightTimerHandle);
		TimerManager.ClearTimer(PredictiveTimerHandle);
		TimerManager.ClearTimer(HomingCycleTimerHandle);
		TimerManager.ClearTimer(HomingShotTimerHandle);
	}

	if (bWasRunning)
	{
		PatternStopped.Broadcast();
	}
}

void UEnemyAttackPatternComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bIsEndingPlay = true;
	StopPattern();
	Super::EndPlay(EndPlayReason);
}

bool UEnemyAttackPatternComponent::RequestShot(EEnemyProjectileType ProjectileType)
{
	if (!bIsRunning) {return false;}

	AActor* TargetActor = AttackTarget.Get();
	if (!IsValid(TargetActor))
	{
		StopPattern();
		return false;
	}

	//通知先のBPなどで死亡・フェーズ変更が起きた場合、古い処理からTimerを再登録しない
	const uint32 ShotExecutionId = ExecutionId;
	ShotRequested.Broadcast(ProjectileType, TargetActor);
	return bIsRunning && ExecutionId == ShotExecutionId;
}

void UEnemyAttackPatternComponent::FireStraightShot()
{
	if (!RequestShot(EEnemyProjectileType::Straight)) {return;}

	//単発Timerを再登録し、処理落ち後に未発射分をまとめ撃ちしない
	GetWorld()->GetTimerManager().SetTimer(StraightTimerHandle, this, &UEnemyAttackPatternComponent::FireStraightShot, Settings.StraightInterval, false);
}

void UEnemyAttackPatternComponent::FirePredictiveShot()
{
	if (!RequestShot(EEnemyProjectileType::Predictive)) {return;}

	GetWorld()->GetTimerManager().SetTimer(PredictiveTimerHandle, this, &UEnemyAttackPatternComponent::FirePredictiveShot, Settings.PredictiveInterval, false);
}

void UEnemyAttackPatternComponent::BeginHomingBurst()
{
	if (!bIsRunning) {return;}

	RemainingHomingShots = Settings.HomingBurstCount;
	HomingBurstStartTime = GetWorld()->GetTimeSeconds();
	FireHomingShot();
}

void UEnemyAttackPatternComponent::FireHomingShot()
{
	if (!bIsRunning || RemainingHomingShots <= 0) {return;}

	--RemainingHomingShots;
	if (!RequestShot(EEnemyProjectileType::Homing)) {return;}

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();

	if (RemainingHomingShots > 0)
	{
		TimerManager.SetTimer(HomingShotTimerHandle, this, &UEnemyAttackPatternComponent::FireHomingShot, Settings.HomingShotInterval, false);
	}
	else
	{
		//連射開始から次の連射開始までをHomingIntervalにする
		const double ElapsedTime = GetWorld()->GetTimeSeconds() - HomingBurstStartTime;
		const float NextBurstDelay = FMath::Max(Settings.HomingInterval - static_cast<float>(ElapsedTime), MinimumTimerDelay);
		TimerManager.SetTimer(HomingCycleTimerHandle, this, &UEnemyAttackPatternComponent::BeginHomingBurst, NextBurstDelay, false);
	}
}
