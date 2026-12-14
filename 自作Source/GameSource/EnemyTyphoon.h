#pragma once

#include "CoreMinimal.h"
#include "Enemy/EnemyBase.h"
#include "Components/EnemyAttackComponent.h"
#include "Engine/DataTable.h"
#include "EnemyTyphoon.generated.h"

class USceneComponent;
class UEnemyObjectSpawnComponent;
class UEnemyAttackPatternComponent;

UENUM(BlueprintType)
enum class EEnemyPhese : uint8
{
	Stay,
	Phese1,
	Phese2,
	Phese3
};

USTRUCT(BlueprintType)
struct FEnemyPhaseData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HealthThreshold = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 ObjectCount = 10;

	//サブ敵生成の改修時に接続する既存の設定値
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 SubEnemyCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Straight", meta = (ClampMin = "0.0"))
	float StraightWindupTime = 0.6f;

	//0の場合、この攻撃系統を無効にする
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Straight", meta = (ClampMin = "0.0"))
	float StraightInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homing", meta = (ClampMin = "0.0"))
	float HomingWindupTime = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homing", meta = (ClampMin = "0.0"))
	float HomingInterval = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homing", meta = (ClampMin = "1"))
	int32 HomingBurstCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homing", meta = (ClampMin = "0.001"))
	float HomingShotInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Predictive", meta = (ClampMin = "0.0"))
	float PredictiveWindupTime = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Predictive", meta = (ClampMin = "0.0"))
	float PredictiveInterval = 0.5f;
};

UCLASS()
class BOMBACTION_API AEnemyTyphoon : public AEnemyBase
{
	GENERATED_BODY()

public:
	AEnemyTyphoon();

	void SpawnObject(int32 SpawnCount);
	bool PrepareProjectileAttack(EEnemyProjectileType ProjectileType);
	bool FireProjectile(EEnemyProjectileType ProjectileType, AActor* TargetActor);
	void UpdateBlackboardState();
	bool StartPhaseAttacks(AActor* TargetActor);
	void StopPhaseAttacks();
	UEnemyAttackPatternComponent* GetAttackPatternComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	void FireStraightProjectile(AActor* TargetActor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	void OnDamage() override;
	void OnDead() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	UEnemyAttackComponent* EnemyAttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	TObjectPtr<UEnemyAttackPatternComponent> AttackPatternComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	USceneComponent* ProjectileSpawnArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	USceneComponent* ObjectSpawnArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	UEnemyObjectSpawnComponent* ObjectSpawnComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (RequiredAssetDataTags = "RowStructure=/Script/BombAction.EnemyPhaseData"))
	TObjectPtr<UDataTable> PhaseDataTable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Phese")
	EEnemyPhese CurrentPhese = EEnemyPhese::Stay;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Object")
	float RotationSpeed = 30.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Attack")
	EEnemyProjectileType PreparedProjectileType = EEnemyProjectileType::Straight;

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Effects")
	void ReceiveProjectileAttackPrepared();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Effects")
	void ReceiveProjectileAttackFired();

private:
	bool LoadPhaseData();
	void UpdatePhase();
	void HandlePatternShot(EEnemyProjectileType ProjectileType, AActor* TargetActor);

	UFUNCTION()
	void OnObjectSpawned(AActor* SpawnedActor);

	TArray<FEnemyPhaseData> PhaseDataRows;
	FEnemyPhaseData CurrentPhaseData;
	bool bIsPhaseDataReady = false;
};
