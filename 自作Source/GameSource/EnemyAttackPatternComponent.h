#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/EnemyAttackComponent.h"
#include "EnemyAttackPatternComponent.generated.h"

struct FEnemyAttackPatternSettings
{
	float StraightWindupTime = 0.6f;
	float StraightInterval = 0.25f;
	float PredictiveWindupTime = 0.7f;
	float PredictiveInterval = 0.5f;
	float HomingWindupTime = 0.9f;
	float HomingInterval = 2.0f;
	int32 HomingBurstCount = 5;
	float HomingShotInterval = 0.1f;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnEnemyPatternShot, EEnemyProjectileType, AActor*);
DECLARE_MULTICAST_DELEGATE(FOnEnemyAttackPatternStopped);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UEnemyAttackPatternComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyAttackPatternComponent();

	bool StartPattern(AActor* TargetActor, const FEnemyAttackPatternSettings& NewSettings);
	void StopPattern();
	bool IsPatternRunning() const {return bIsRunning;}

	FOnEnemyPatternShot ShotRequested;
	FOnEnemyAttackPatternStopped PatternStopped;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void FireStraightShot();
	void FirePredictiveShot();
	void BeginHomingBurst();
	void FireHomingShot();
	bool RequestShot(EEnemyProjectileType ProjectileType);

	FEnemyAttackPatternSettings Settings;
	TWeakObjectPtr<AActor> AttackTarget;
	FTimerHandle StraightTimerHandle;
	FTimerHandle PredictiveTimerHandle;
	FTimerHandle HomingCycleTimerHandle;
	FTimerHandle HomingShotTimerHandle;
	double HomingBurstStartTime = 0.0;
	int32 RemainingHomingShots = 0;
	uint32 ExecutionId = 0;
	bool bIsRunning = false;
	bool bIsEndingPlay = false;
};
