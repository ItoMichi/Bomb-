#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Components/EnemyAttackComponent.h"
#include "BTT_FireProjectile.generated.h"

class UBehaviorTree;

UENUM()
enum class EEnemyProjectileTaskAction : uint8
{
	Prepare UMETA(DisplayName = "Prepare"),
	Fire UMETA(DisplayName = "Fire")
};

UCLASS()
class BOMBACTION_API UBTT_FireProjectile : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_FireProjectile();

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, Category = "Attack")
	EEnemyProjectileTaskAction TaskAction = EEnemyProjectileTaskAction::Fire;

	UPROPERTY(EditAnywhere, Category = "Attack")
	EEnemyProjectileType ProjectileType = EEnemyProjectileType::Straight;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;
};
