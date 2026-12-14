#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthManagerComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDead);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDamage);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UHealthManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthManagerComponent();

	float AddCurrentHP(float Delta);

	UFUNCTION(BlueprintCallable, Category = "Health")
	float Damage(float Delta);

	float Heal(float HealPoint);

	bool bIsDead = false;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDead OnDead;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDead OnDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health")
	float MaxHP = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	float CurrentHP = 100.0f;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

protected:
	virtual void BeginPlay() override;
};
