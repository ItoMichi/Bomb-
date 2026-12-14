#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "BombPlayer.generated.h"

class UBombComponent;
class UGaugeManagerComponent;
class UHealthManagerComponent;
class UInputAction;
class UInputMappingContext;
class UModeManagerComponent;

UENUM(BlueprintType)
enum class EJumpStage : uint8
{
	Ground,
	JumpStart,
	JumpUp,
	JumpFall,
	Land
};

UCLASS()
class BOMBACTION_API ABombPlayer : public ACharacter
{
	GENERATED_BODY()

public:
	ABombPlayer();

	FVector2D MoveInput = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Input")
	FVector InputDirection = FVector::ZeroVector;

	bool bIsInputJump = false;

	UPROPERTY(BlueprintReadWrite, Category = "Input")
	bool bIsInputAiming = false;

	//移動設定
	UPROPERTY(EditDefaultsOnly, Category = "Status|Move")
	float MoveSpeed = 800.0f;

	//ジャンプ設定
	UPROPERTY(EditDefaultsOnly, Category = "Status|Jump")
	float JumpPower = 600.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Status|Jump")
	int32 MaxJumpCount = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Status|Jump")
	int32 CurrentJumpCount = 0;

	//アニメーション用移動情報
	UPROPERTY(BlueprintReadOnly, Category = "Animation|Move")
	float Speed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	bool bInAir = false;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Bomb")
	float BombMovePitch = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	float VelocityZ = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	float CurrentZ = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	float StartJumpZ = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	float EndJumpZ = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation|Jump")
	EJumpStage JumpStage = EJumpStage::Ground;

	UFUNCTION(BlueprintPure, Category = "Animation|Jump")
	bool bIsBombHorizontalMove() const;

	UFUNCTION(BlueprintPure, Category = "Animation|Bomb")
	bool IsBombMoving() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Effect")
	void PlayBombEffect();

	UFUNCTION(BlueprintCallable, Category = "Jump")
	void StartJump();

	void EndAiming();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	//入力処理
	void MovePlayer(const FInputActionValue& Value);
	void StopMovePlayer(const FInputActionValue& Value);
	void LookPlayer(const FInputActionValue& Value);
	void Aiming(const FInputActionValue& Value);
	void StopAiming(const FInputActionValue& Value);
	void ChangeMode();
	void InputPlayBomb();
	void SetJump();
	void ReleaseJump();

	//状態更新
	void UpdataAnimState();
	void UpdataJumpStage();
	void UpdateBombMoveRotation();

	//入力アセット
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BombAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ChangeModeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AimAction;

	//プレイヤー機能
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBombComponent> BombComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UModeManagerComponent> ModeManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGaugeManagerComponent> GaugeManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthManagerComponent> HealthManager;

private:
	bool bIsCheckInAir = false;
};
