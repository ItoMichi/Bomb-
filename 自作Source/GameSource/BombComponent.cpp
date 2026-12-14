#include "Components/BombComponent.h"
#include "Actors/BombProjectile.h"
#include "Camera/CameraComponent.h"
#include "Components/GaugeManagerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/BombPlayer.h"
#include "Engine/World.h"

namespace
{
	constexpr float BombMoveAnimationDuration = 0.5f;
	constexpr float BombHorizontalMoveDuration = 0.5f;
}

UBombComponent::UBombComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBombComponent::BeginPlay()
{
	Super::BeginPlay();

	//必要なコンポーネント
	BombPlayer = Cast<ABombPlayer>(GetOwner());
	GaugeManager = GetOwner()->FindComponentByClass<UGaugeManagerComponent>();
	PlayerCamera = BombPlayer->FindComponentByClass<UCameraComponent>();
	PlayerSpringArm = BombPlayer->FindComponentByClass<USpringArmComponent>();

	//カメラ初期値
	StartCameraLocation = PlayerCamera->GetRelativeLocation();
	DefaultFOV = PlayerCamera->FieldOfView;
	DefaultSpringArmSocketOffset = PlayerSpringArm->SocketOffset;
	DefaultCameraArmLength = PlayerSpringArm->TargetArmLength;
	PlayerSpringArm->bEnableCameraLag = true;
	PlayerSpringArm->CameraLagSpeed = DefaultCameraLagSpeed;
	PlayerSpringArm->CameraLagMaxDistance = BombCameraLagMaxDistance;

	//移動初期値
	DefaultGravity = BombPlayer->GetCharacterMovement()->GravityScale;
}

void UBombComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	//カメラ状態を更新
	UpdateAimCamera(DeltaTime);
	UpdateBombCameraFOV(DeltaTime);
	UpdateBombCameraOffset(DeltaTime);
	UpdateBombCameraDistance(DeltaTime);
	UpdateBombCameraLag(DeltaTime);
}

void UBombComponent::PlayBomb()
{
	//照準中は攻撃、それ以外爆発移動
	if (BombPlayer->bIsInputAiming)
	{
		if (TryPlayAttackBomb())
		{
			OnPlayAttackBomb.Broadcast();
		}
	}
	else
	{
		PlayMoveBomb();
		OnPlayBomb.Broadcast();
	}
}

void UBombComponent::PlayAttackBomb()
{
	TryPlayAttackBomb();
}

bool UBombComponent::TryPlayAttackBomb()
{
	UWorld* const World = GetWorld();
	if (!World || !BombProjectileClass) {return false;}

	//右手ソケットから弾を生成
	const FVector SpawnLocation = BombPlayer->GetMesh()->GetSocketLocation(TEXT("index_metacarpal_r"));
	const FRotator SpawnRotation = PlayerCamera->GetComponentRotation();
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = BombPlayer;
	SpawnParams.Instigator = BombPlayer;
	ABombProjectile* const SpawnedProjectile = World->SpawnActor<ABombProjectile>(BombProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (!IsValid(SpawnedProjectile)) {return false;}

	//射程距離から弾の寿命を設定
	SpawnedProjectile->InitializeProjectile(ShotRange);
	GaugeManager->AddCurrentGauge(-BombCost);
	return true;
}

void UBombComponent::PlayMoveBomb()
{
	//爆発移動アニメーション開始
	bIsBombMoving = true;
	GetWorld()->GetTimerManager().ClearTimer(BombMoveAnimTimeHandle);
	GetWorld()->GetTimerManager().SetTimer(BombMoveAnimTimeHandle, this, &UBombComponent::EndBombMoving, BombMoveAnimationDuration, false);

	//入力状態から爆発速度を計算
	const bool bHasMoveInput = !BombPlayer->InputDirection.IsNearlyZero();
	const bool bHasJumpInput = BombPlayer->bIsInputJump;
	const bool bIsFalling = BombPlayer->GetCharacterMovement()->IsFalling();
	FVector MoveVelocity;
	if (bIsFalling)
	{
		MoveVelocity = CalculateAirBombVelocity(bHasMoveInput, bHasJumpInput);
	}
	else
	{
		MoveVelocity = CalculateGroundBombVelocity(bHasMoveInput);
	}

	//爆発速度を適用
	LastBombMoveDirection = MoveVelocity.GetSafeNormal();
	BombPlayer->LaunchCharacter(MoveVelocity, true, true);
	GaugeManager->AddCurrentGauge(-BombCost);
}

void UBombComponent::StartMoveBomb()
{
	GetWorld()->GetTimerManager().ClearTimer(BombHorizontalMoveTimeHandle);

	const bool bWasMovingHorizontally = bIsBombHorizontalMove;
	bIsBombHorizontalMove = true;

	//重力とタイマーを先に確定する
	BombPlayer->GetCharacterMovement()->GravityScale = 0.0f;
	GetWorld()->GetTimerManager().SetTimer(BombHorizontalMoveTimeHandle, this, &UBombComponent::EndMoveBomb, BombHorizontalMoveDuration, false);

	if (!bWasMovingHorizontally)
	{
		OnStartMoveBomb.Broadcast();
	}
}

void UBombComponent::EndMoveBomb()
{
	const bool bWasMovingHorizontally = bIsBombHorizontalMove;
	bIsBombHorizontalMove = false;

	BombPlayer->GetCharacterMovement()->GravityScale = DefaultGravity;
	TargetBombCameraOffsetY = 0.0f;
	GetWorld()->GetTimerManager().ClearTimer(BombHorizontalMoveTimeHandle);

	if (bWasMovingHorizontally)
	{
		OnEndMoveBomb.Broadcast();
	}
}

FVector UBombComponent::CalculateAirBombVelocity(bool bHasMoveInput, bool bHasJumpInput)
{
	FVector MoveVelocity = FVector::ZeroVector;

	//移動入力で横方向爆発加算
	if (bHasMoveInput)
	{
		StartMoveBomb();
		ApplyBombCameraKick(BombPlayer->InputDirection);

		const FVector CurrentVelocity = BombPlayer->GetVelocity();
		const FVector BombVelocity = BombPlayer->InputDirection * BombHorizontalPower;
		MoveVelocity = CurrentVelocity + BombVelocity;

		FVector HorizontalVelocity(MoveVelocity.X, MoveVelocity.Y, 0.0f);
		HorizontalVelocity = HorizontalVelocity.GetClampedToMaxSize(BombMaxHorizontalSpeed);
		MoveVelocity.X = HorizontalVelocity.X;
		MoveVelocity.Y = HorizontalVelocity.Y;
		MoveVelocity.Z = 0.0f;
	}

	//ジャンプ入力で上方向爆発加算
	if (bHasJumpInput)
	{
		if (!bHasMoveInput)
		{
			EndMoveBomb();
		}
		TargetBombCameraOffsetZ = FMath::Clamp(-BombCameraUpKickOffset, -BombCameraMaxUpOffset, BombCameraMaxUpOffset);
		MoveVelocity += FVector::UpVector * BombUpPower;
	}

	//入力がない場合も上方向へ爆発
	if (!bHasMoveInput && !bHasJumpInput)
	{
		EndMoveBomb();
		MoveVelocity += FVector::UpVector * BombUpPower;
	}

	return MoveVelocity;
}

FVector UBombComponent::CalculateGroundBombVelocity(bool bHasMoveInput)
{
	//地上の横方向爆発
	if (bHasMoveInput)
	{
		StartMoveBomb();
		ApplyBombCameraKick(BombPlayer->InputDirection);
		FVector MoveVelocity = BombPlayer->InputDirection * BombHorizontalPower;
		MoveVelocity.Z = BombMoveOffset;
		return MoveVelocity;
	}

	//移動入力がない場合は上方向へ爆発
	EndMoveBomb();
	TargetBombCameraOffsetZ = FMath::Clamp(-BombCameraUpKickOffset, -BombCameraMaxUpOffset, BombCameraMaxUpOffset);
	return FVector::UpVector * BombUpPower;
}

void UBombComponent::ApplyBombCameraKick(const FVector& MoveDirection)
{
	if (!PlayerCamera) {return;}

	//爆発方向とカメラ右方向の内積から横オフセットを決定
	const FVector CameraRight = PlayerCamera->GetRightVector();
	const float RightAmount = FVector::DotProduct(MoveDirection.GetSafeNormal(), CameraRight);
	const float CameraKick = -RightAmount * BombCameraKickOffset;
	TargetBombCameraOffsetY = FMath::Clamp(CameraKick, -BombCameraMaxOffset, BombCameraMaxOffset);
}

void UBombComponent::EndBombMoving()
{
	bIsBombMoving = false;
}

void UBombComponent::UpdateAimCamera(float DeltaTime)
{
	//照準状態に応じてカメラ位置を補間
	FVector TargetLocation = StartCameraLocation;
	if (BombPlayer->bIsInputAiming)
	{
		TargetLocation = TargetCameraLocation;
	}
	const FVector NextLocation = FMath::VInterpTo(PlayerCamera->GetRelativeLocation(), TargetLocation, DeltaTime, AimInterpSpeed);
	PlayerCamera->SetRelativeLocation(NextLocation);
}

void UBombComponent::UpdateBombCameraFOV(float DeltaTime)
{
	//横方向速度から目標FOVを計算
	FVector HorizontalVelocity = BombPlayer->GetVelocity();
	HorizontalVelocity.Z = 0.0f;
	const float HorizontalSpeed = HorizontalVelocity.Size();
	float TargetFOV = DefaultFOV;

	if (bIsBombHorizontalMove)
	{
		const float SpeedRate = FMath::Clamp(HorizontalSpeed / SpeedForMaxFOV, 0.0f, 1.0f);
		TargetFOV = FMath::Lerp(DefaultFOV, MaxMoveFOV, SpeedRate);
	}

	//FOVを滑らかに
	const float NewFOV = FMath::FInterpTo(PlayerCamera->FieldOfView, TargetFOV, DeltaTime, FOVInterpSpeed);
	PlayerCamera->SetFieldOfView(NewFOV);
}

void UBombComponent::UpdateBombCameraOffset(float DeltaTime)
{
	TargetBombCameraOffsetZ = 0.0f;

	//横方向オフセットを補間
	float CameraInterpSpeed = BombCameraReturnSpeed;
	if (!FMath::IsNearlyZero(TargetBombCameraOffsetY))
	{
		CameraInterpSpeed = BombCameraKickInterpSpeed;
	}
	CurrentBombCameraOffsetY = FMath::FInterpTo(CurrentBombCameraOffsetY, TargetBombCameraOffsetY, DeltaTime, CameraInterpSpeed);

	//縦方向オフセットを補間
	CurrentBombCameraOffsetZ = FMath::FInterpTo(CurrentBombCameraOffsetZ, TargetBombCameraOffsetZ, DeltaTime, BombCameraReturnSpeed);

	//SpringArmへ反映
	FVector NewSocketOffset = DefaultSpringArmSocketOffset;
	NewSocketOffset.Y += CurrentBombCameraOffsetY;
	NewSocketOffset.Z += CurrentBombCameraOffsetZ;
	PlayerSpringArm->SocketOffset = NewSocketOffset;
}

void UBombComponent::UpdateBombCameraDistance(float DeltaTime)
{
	//横方向爆発中カメラ距離を伸ばす
	float TargetCameraArmLength = DefaultCameraArmLength;
	if (bIsBombHorizontalMove)
	{
		TargetCameraArmLength += BombCameraDistanceOffset;
	}

	const float NewCameraArmLength = FMath::FInterpTo(PlayerSpringArm->TargetArmLength, TargetCameraArmLength, DeltaTime, BombCameraDistanceInterpSpeed);
	PlayerSpringArm->TargetArmLength = NewCameraArmLength;
}

void UBombComponent::UpdateBombCameraLag(float DeltaTime)
{
	//横方向爆発中追従速度を下げる
	float TargetCameraLagSpeed = DefaultCameraLagSpeed;
	if (bIsBombHorizontalMove)
	{
		TargetCameraLagSpeed = BombCameraLagSpeed;
	}
	const float NewCameraLagSpeed = FMath::FInterpTo(PlayerSpringArm->CameraLagSpeed, TargetCameraLagSpeed, DeltaTime, CameraLagInterpSpeed);
	PlayerSpringArm->CameraLagSpeed = NewCameraLagSpeed;
}

bool UBombComponent::GetIsBombHorizontalMove() const
{
	return bIsBombHorizontalMove;
}

bool UBombComponent::GetIsBombMoving() const
{
	return bIsBombMoving;
}

FVector UBombComponent::GetLastBombMoveDirection() const
{
	return LastBombMoveDirection;
}
