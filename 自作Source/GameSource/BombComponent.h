#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Components/ActorComponent.h"
#include "BombComponent.generated.h"

class ABombPlayer;
class ABombProjectile;
class UCameraComponent;
class UGaugeManagerComponent;
class USpringArmComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayBomb);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayAttackBomb);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStartMoveBomb);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEndMoveBomb);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UBombComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBombComponent();

	void PlayBomb();
	void PlayMoveBomb();
	void StartMoveBomb();
	void EndMoveBomb();
	void PlayAttackBomb();
	bool GetIsBombHorizontalMove() const;
	bool GetIsBombMoving() const;
	FVector GetLastBombMoveDirection() const;

	UPROPERTY(BlueprintAssignable, Category = "Bomb")
	FOnPlayBomb OnPlayBomb;

	UPROPERTY(BlueprintAssignable, Category = "Bomb")
	FOnPlayAttackBomb OnPlayAttackBomb;

	UPROPERTY(BlueprintAssignable, Category = "Bomb")
	FOnStartMoveBomb OnStartMoveBomb;

	UPROPERTY(BlueprintAssignable, Category = "Bomb")
	FOnEndMoveBomb OnEndMoveBomb;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	//爆発移動設定
	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombHorizontalPower = 4000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombMaxHorizontalSpeed = 6000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombUpPower = 4000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombMoveOffset = 800.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombAttackPower = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb")
	float BombCost = 0.2f;

	//射撃設定
	UPROPERTY(EditDefaultsOnly, Category = "Aim|Shot")
	float ShotRange = 10000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Aim|Shot")
	float ProjectileSpawnOffset = 350.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Aim|Shot")
	TSubclassOf<ABombProjectile> BombProjectileClass;

	//照準カメラ設定
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Aim|Camera")
	FVector StartCameraLocation = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Aim|Camera")
	FVector TargetCameraLocation = FVector(700.0f, 90.0f, 100.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Aim|Camera")
	float AimInterpSpeed = 10.0f;

	//爆発カメラ設定
	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float DefaultFOV = 90.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float MaxMoveFOV = 110.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float SpeedForMaxFOV = 6000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float FOVInterpSpeed = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraKickOffset = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraMaxOffset = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraUpKickOffset = 70.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraMaxUpOffset = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraKickInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float TargetBombCameraOffsetY = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float TargetBombCameraOffsetZ = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraReturnSpeed = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraDistanceOffset = 200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraDistanceInterpSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float DefaultCameraLagSpeed = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraLagSpeed = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float BombCameraLagMaxDistance = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Bomb|Camera")
	float CameraLagInterpSpeed = 6.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Bomb")
	FVector LastBombMoveDirection = FVector::UpVector;

private:
	bool TryPlayAttackBomb();
	FVector CalculateAirBombVelocity(bool bHasMoveInput, bool bHasJumpInput);
	FVector CalculateGroundBombVelocity(bool bHasMoveInput);
	void ApplyBombCameraKick(const FVector& MoveDirection);
	void EndBombMoving();
	void UpdateAimCamera(float DeltaTime);
	void UpdateBombCameraFOV(float DeltaTime);
	void UpdateBombCameraOffset(float DeltaTime);
	void UpdateBombCameraDistance(float DeltaTime);
	void UpdateBombCameraLag(float DeltaTime);

	float DefaultGravity = 0.0f;
	float DefaultCameraArmLength = 0.0f;
	float CurrentBombCameraOffsetY = 0.0f;
	float CurrentBombCameraOffsetZ = 0.0f;
	FVector DefaultSpringArmSocketOffset = FVector::ZeroVector;
	bool bIsBombHorizontalMove = false;
	bool bIsBombMoving = false;

	FTimerHandle BombHorizontalMoveTimeHandle;
	FTimerHandle BombMoveAnimTimeHandle;

	UPROPERTY()
	TObjectPtr<ABombPlayer> BombPlayer;

	UPROPERTY()
	TObjectPtr<UGaugeManagerComponent> GaugeManager;

	UPROPERTY()
	TObjectPtr<UCameraComponent> PlayerCamera;

	UPROPERTY()
	TObjectPtr<USpringArmComponent> PlayerSpringArm;
};
