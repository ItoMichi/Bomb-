#include "Components/GaugeManagerComponent.h"
#include "Components/ModeManagerComponent.h"
#include "Engine/World.h"

UGaugeManagerComponent::UGaugeManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGaugeManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	//必要な参照と更新タイマーを初期化
	ModeManager = GetOwner()->FindComponentByClass<UModeManagerComponent>();
	CurrentGauge = MaxGauge;
	GetWorld()->GetTimerManager().SetTimer(GaugeTimerHandle, this, &UGaugeManagerComponent::UpdateGauge, ChangeIntervalGauge, true);
}

void UGaugeManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(GaugeTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void UGaugeManagerComponent::UpdateGauge()
{
	float Delta = 0.0f;

	//モードごとにゲージを増減
	switch (ModeManager->GetCurrentMode())
	{
	case EPlayerMode::Normal:
		Delta += DeltaGauge;
		break;

	case EPlayerMode::Bomb:
		Delta -= DeltaGauge / 2.0f;
		break;

	case EPlayerMode::CoolDown:
		Delta += DeltaGauge * 6.0f;
		break;
	}

	CurrentGauge = FMath::Clamp(CurrentGauge + Delta, 0.0f, MaxGauge);

	//ゲージ量に応じてクールダウンを切り替え
	if (IsEmpty())
	{
		ModeManager->EnterCoolDown();
	}
	else if (ModeManager->IsCoolDown() && IsFull())
	{
		ModeManager->ExitCoolDown();
	}
}

float UGaugeManagerComponent::GetCurrentGauge() const
{
	return CurrentGauge;
}

float UGaugeManagerComponent::AddCurrentGauge(float Delta)
{
	CurrentGauge += Delta;
	return CurrentGauge;
}

float UGaugeManagerComponent::GetMaxGauge() const
{
	return MaxGauge;
}

bool UGaugeManagerComponent::IsEmpty() const
{
	return CurrentGauge <= 0.0f;
}

bool UGaugeManagerComponent::IsFull() const
{
	return CurrentGauge >= MaxGauge;
}

float UGaugeManagerComponent::GetGaugePercent() const
{
	if (MaxGauge <= 0.0f) {return 0.0f;}
	return CurrentGauge / MaxGauge;
}
