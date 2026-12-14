#include "Player/BombPlayer.h"
#include "Components/BombComponent.h"
#include "Components/GaugeManagerComponent.h"
#include "Components/HealthManagerComponent.h"
#include "Components/ModeManagerComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

ABombPlayer::ABombPlayer()
{
	PrimaryActorTick.bCanEverTick = true;

	//プレイヤー機能を構築
	BombComponent = CreateDefaultSubobject<UBombComponent>(TEXT("BombComponent"));
	ModeManager = CreateDefaultSubobject<UModeManagerComponent>(TEXT("ModeManager"));
	GaugeManager = CreateDefaultSubobject<UGaugeManagerComponent>(TEXT("GaugeManager"));
	HealthManager = CreateDefaultSubobject<UHealthManagerComponent>(TEXT("HealthManager"));

	//カメラ方向基準で移動
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
}

void ABombPlayer::BeginPlay()
{
	Super::BeginPlay();

	//初期移動設定
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	//Enhanced Inputを登録
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	//初期ジャンプ位置を記録
	StartJumpZ = GetActorLocation().Z;
	EndJumpZ = StartJumpZ;
}

void ABombPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//プレイヤー状態を更新
	UpdataAnimState();
	UpdataJumpStage();
	UpdateBombMoveRotation();
}

void ABombPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput) {return;}

	//移動入力
	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABombPlayer::MovePlayer);
	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &ABombPlayer::StopMovePlayer);
	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Canceled, this, &ABombPlayer::StopMovePlayer);

	//視点入力
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABombPlayer::LookPlayer);

	//爆発入力
	EnhancedInput->BindAction(BombAction, ETriggerEvent::Started, this, &ABombPlayer::InputPlayBomb);

	//照準入力
	EnhancedInput->BindAction(AimAction, ETriggerEvent::Started, this, &ABombPlayer::Aiming);
	EnhancedInput->BindAction(AimAction, ETriggerEvent::Completed, this, &ABombPlayer::StopAiming);
	EnhancedInput->BindAction(AimAction, ETriggerEvent::Canceled, this, &ABombPlayer::StopAiming);

	//ジャンプ入力
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ABombPlayer::SetJump);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ABombPlayer::ReleaseJump);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ABombPlayer::StartJump);

	//モード切り替え入力
	EnhancedInput->BindAction(ChangeModeAction, ETriggerEvent::Started, this, &ABombPlayer::ChangeMode);
}

void ABombPlayer::StartJump()
{
	if (CurrentJumpCount >= MaxJumpCount) {return;}

	//現在の垂直速度を消してジャンプ
	JumpStage = EJumpStage::JumpStart;
	FVector Velocity = GetCharacterMovement()->Velocity;
	Velocity.Z = 0.0f;
	GetCharacterMovement()->Velocity = Velocity;
	LaunchCharacter(FVector(0.0f, 0.0f, JumpPower), false, true);
	++CurrentJumpCount;
}

void ABombPlayer::MovePlayer(const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>();
	if (!Controller) {return;}

	//カメラYawを基準に移動方向を計算
	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation(0.0f, Rotation.Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	//移動入力を適用
	AddMovementInput(ForwardDirection, MoveInput.Y);
	AddMovementInput(RightDirection, MoveInput.X);

	//入力方向をワールド方向へ変換
	InputDirection = ForwardDirection * MoveInput.Y + RightDirection * MoveInput.X;
	if (!InputDirection.IsNearlyZero())
	{
		InputDirection.Normalize();
	}
	else
	{
		InputDirection = FVector::ZeroVector;
	}
}

void ABombPlayer::StopMovePlayer(const FInputActionValue&)
{
	MoveInput = FVector2D::ZeroVector;
	InputDirection = FVector::ZeroVector;
}

void ABombPlayer::LookPlayer(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

void ABombPlayer::ChangeMode()
{
	ModeManager->ChangeMode();
}

void ABombPlayer::InputPlayBomb()
{
	if (!ModeManager->IsBombMode()) {return;}
	BombComponent->PlayBomb();
}

void ABombPlayer::SetJump()
{
	bIsInputJump = true;
}

void ABombPlayer::ReleaseJump()
{
	bIsInputJump = false;
}

void ABombPlayer::Aiming(const FInputActionValue&)
{
	if (!ModeManager->IsBombMode()) {return;}

	//カメラ方向へプレイヤーを向ける
	bIsInputAiming = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
}

void ABombPlayer::StopAiming(const FInputActionValue&)
{
	EndAiming();
}

void ABombPlayer::EndAiming()
{
	//通常の移動方向回転へ戻す
	bIsInputAiming = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
}

void ABombPlayer::UpdataAnimState()
{
	//アニメーション参照値を更新
	Speed = GetVelocity().Size2D();
	bInAir = GetCharacterMovement()->IsFalling();
	VelocityZ = GetVelocity().Z;
	CurrentZ = GetActorLocation().Z;

	//ジャンプ開始地点を記録
	if (!bIsCheckInAir && bInAir)
	{
		StartJumpZ = CurrentZ;
		EndJumpZ = StartJumpZ;
	}
	bIsCheckInAir = bInAir;

	//最高到達点を更新
	if (bInAir && CurrentZ > EndJumpZ)
	{
		EndJumpZ = CurrentZ;
	}

	//着地時にジャンプ回数をリセット
	if (!bInAir)
	{
		CurrentJumpCount = 0;
	}
}

void ABombPlayer::UpdataJumpStage()
{
	//ジャンプ状態を速度と接地状態から更新
	switch (JumpStage)
	{
	case EJumpStage::Ground:
		if (bInAir)
		{
			JumpStage = EJumpStage::JumpStart;
		}
		break;

	case EJumpStage::JumpStart:
		if (VelocityZ >= 0.0f)
		{
			JumpStage = EJumpStage::JumpUp;
		}
		break;

	case EJumpStage::JumpUp:
		if (VelocityZ <= 0.0f)
		{
			JumpStage = EJumpStage::JumpFall;
		}
		break;

	case EJumpStage::JumpFall:
		if (VelocityZ > 0.0f)
		{
			JumpStage = EJumpStage::JumpUp;
		}
		else if (!bInAir)
		{
			JumpStage = EJumpStage::Land;
		}
		break;

	case EJumpStage::Land:
		JumpStage = EJumpStage::Ground;
		break;
	}
}

void ABombPlayer::UpdateBombMoveRotation()
{
	if (!IsValid(BombComponent)) {return;}
	if (!BombComponent->GetIsBombMoving()) {return;}

	//爆発方向から身体のPitchを計算
	const FVector Direction = BombComponent->GetLastBombMoveDirection();
	const float HorizontalAmount = FVector(Direction.X, Direction.Y, 0.0f).Size();
	BombMovePitch = FMath::RadiansToDegrees(FMath::Atan2(Direction.Z, HorizontalAmount));
}

bool ABombPlayer::bIsBombHorizontalMove() const
{
	if (!IsValid(BombComponent)) {return false;}
	return BombComponent->GetIsBombHorizontalMove();
}

bool ABombPlayer::IsBombMoving() const
{
	if (!IsValid(BombComponent)) {return false;}
	return BombComponent->GetIsBombMoving();
}
