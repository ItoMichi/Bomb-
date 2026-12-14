#include "Components/ModeManagerComponent.h"
#include "Components/HealthManagerComponent.h"

UModeManagerComponent::UModeManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UModeManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	HealthManager = GetOwner()->FindComponentByClass<UHealthManagerComponent>();
}

void UModeManagerComponent::ChangeMode()
{
	if (CurrentMode == EPlayerMode::CoolDown) {return;}

	//NormalとBombを切り替え
	switch (CurrentMode)
	{
	case EPlayerMode::Normal:
		SetMode(EPlayerMode::Bomb);
		break;

	case EPlayerMode::Bomb:
		SetMode(EPlayerMode::Normal);
		break;

	case EPlayerMode::CoolDown:
		break;
	}
}

void UModeManagerComponent::EnterCoolDown()
{
	if (IsCoolDown()) {return;}

	constexpr float CoolDownDamage = 5.0f;
	CurrentMode = EPlayerMode::CoolDown;
	HealthManager->Damage(CoolDownDamage);
	if (IsCoolDown())
	{
		OnModeChanged.Broadcast();
	}
}

void UModeManagerComponent::ExitCoolDown()
{
	SetMode(EPlayerMode::Normal);
}

EPlayerMode UModeManagerComponent::GetCurrentMode() const
{
	return CurrentMode;
}

bool UModeManagerComponent::IsNormalMode() const
{
	return CurrentMode == EPlayerMode::Normal;
}

bool UModeManagerComponent::IsBombMode() const
{
	return CurrentMode == EPlayerMode::Bomb;
}

bool UModeManagerComponent::IsCoolDown() const
{
	return CurrentMode == EPlayerMode::CoolDown;
}

void UModeManagerComponent::SetMode(EPlayerMode NewMode)
{
	if (CurrentMode == NewMode) {return;}

	CurrentMode = NewMode;
	OnModeChanged.Broadcast();
}
