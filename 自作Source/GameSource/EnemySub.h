#pragma once

#include "CoreMinimal.h"
#include "Enemy/EnemyBase.h"
#include "Engine/TimerHandle.h"
#include "EnemySub.generated.h"

class UEnemyAttackComponent;
class USceneComponent;

UCLASS()
class BOMBACTION_API AEnemySub : public AEnemyBase
{
	GENERATED_BODY()

public:
	AEnemySub();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	void FireStraightProjectile(AActor* TargetActor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void OnDamage() override;
	void OnDead() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	UEnemyAttackComponent* EnemyAttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	USceneComponent* ProjectileSpawnArea;

	//次の攻撃までの時間間隔
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	float AttackInterval = 3.0f;

	//予備動作から攻撃までの時間
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	float AttackDelay = 1.0f;

private:
	bool TryFireStraightProjectile(AActor* TargetActor);
	void NextAttack();
	void BeginAttack();
	void Attack();

	FTimerHandle AttackIntervalTimerHandle;
	FTimerHandle AttackDelayTimerHandle;

	UPROPERTY()
	TObjectPtr<AActor> AttackTarget;
};
