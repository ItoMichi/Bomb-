#include "Components/HealthManagerComponent.h"

UHealthManagerComponent::UHealthManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = MaxHP;
}

float UHealthManagerComponent::AddCurrentHP(float Delta)
{
	CurrentHP = FMath::Clamp(CurrentHP + Delta, 0.0f, MaxHP);
	return CurrentHP;
}

float UHealthManagerComponent::Damage(float Delta)
{
	if (bIsDead) {return CurrentHP;}

	//HPを減らしてダメージイベント通知
	AddCurrentHP(-Delta);
	OnDamage.Broadcast();

	//死亡済みの場合、通知を重ねない
	if (!bIsDead && CurrentHP <= 0.0f)
	{
		bIsDead = true;
		OnDead.Broadcast();
	}

	return CurrentHP;
}

float UHealthManagerComponent::Heal(float HealPoint)
{
	return AddCurrentHP(HealPoint);
}

float UHealthManagerComponent::GetHealthPercent() const
{
	if (MaxHP <= 0.0f) {return 0.0f;}
	return CurrentHP / MaxHP;
}
