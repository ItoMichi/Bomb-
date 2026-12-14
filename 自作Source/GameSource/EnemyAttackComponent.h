#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyAttackComponent.generated.h"

class AActor;
class AEnemyProjectileBase;

UENUM(BlueprintType)
enum class EEnemyProjectileType : uint8
{
	Straight UMETA(DisplayName = "Straight"),
	Homing UMETA(DisplayName = "Homing"),
	Predictive UMETA(DisplayName = "Predictive")
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UEnemyAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyAttackComponent();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	AEnemyProjectileBase* FireStraightProjectile(AActor* TargetActor, const FVector& SpawnLocation);

	AEnemyProjectileBase* FireProjectile(EEnemyProjectileType ProjectileType, AActor* TargetActor, const FVector& SpawnLocation);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	TSubclassOf<AEnemyProjectileBase> StraightProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	TSubclassOf<AEnemyProjectileBase> HomingProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	TSubclassOf<AEnemyProjectileBase> PredictiveProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Prediction", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float PredictionStrength = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Prediction", meta = (ClampMin = "0.0"))
	float MaxPredictionTime = 1.0f;

private:
	TSubclassOf<AEnemyProjectileBase> GetProjectileClass(EEnemyProjectileType ProjectileType) const;
	FVector CalculateAimLocation(EEnemyProjectileType ProjectileType, AActor* TargetActor, const FVector& SpawnLocation, float ProjectileSpeed) const;
	void IgnoreOwnProjectiles(AEnemyProjectileBase* NewProjectile);

	TArray<TWeakObjectPtr<AEnemyProjectileBase>> ActiveProjectiles;
};
