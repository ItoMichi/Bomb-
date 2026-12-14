#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ModeManagerComponent.generated.h"

class UHealthManagerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnChangeMode);

UENUM(BlueprintType)
enum class EPlayerMode : uint8
{
	Normal,
	Bomb,
	CoolDown
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UModeManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UModeManagerComponent();

	void ChangeMode();
	void EnterCoolDown();
	void ExitCoolDown();

	EPlayerMode GetCurrentMode() const;
	bool IsNormalMode() const;
	bool IsBombMode() const;
	bool IsCoolDown() const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mode")
	EPlayerMode CurrentMode = EPlayerMode::Normal;

	UPROPERTY(BlueprintAssignable, Category = "Mode")
	FOnChangeMode OnModeChanged;

protected:
	virtual void BeginPlay() override;

private:
	void SetMode(EPlayerMode NewMode);

	UPROPERTY()
	TObjectPtr<UHealthManagerComponent> HealthManager;
};
