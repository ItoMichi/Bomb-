#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Components/ActorComponent.h"
#include "GaugeManagerComponent.generated.h"

class UModeManagerComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UGaugeManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGaugeManagerComponent();

	float GetCurrentGauge() const;
	float AddCurrentGauge(float Delta);
	float GetMaxGauge() const;
	bool IsEmpty() const;
	bool IsFull() const;

	UFUNCTION(BlueprintPure, Category = "Gauge")
	float GetGaugePercent() const;

	UPROPERTY(EditDefaultsOnly, Category = "Gauge")
	float MaxGauge = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Gauge")
	float CurrentGauge = 100.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void UpdateGauge();

	UPROPERTY(EditDefaultsOnly, Category = "Gauge")
	float DeltaGauge = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Gauge")
	float ChangeIntervalGauge = 0.5f;

	FTimerHandle GaugeTimerHandle;

	UPROPERTY()
	TObjectPtr<UModeManagerComponent> ModeManager;
};
