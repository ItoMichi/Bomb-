#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_RunTyphoonAttacks.generated.h"

class AEnemyTyphoon;
class UEnemyAttackPatternComponent;
class UBehaviorTree;

UCLASS()
class BOMBACTION_API UBTT_RunTyphoonAttacks : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_RunTyphoonAttacks();
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;

private:
	void HandlePatternStopped();
	void StopAttacks();

	TWeakObjectPtr<AEnemyTyphoon> ControlledEnemy;
	TWeakObjectPtr<UEnemyAttackPatternComponent> ActivePattern;
	TWeakObjectPtr<UBehaviorTreeComponent> ActiveOwnerComp;
	FDelegateHandle StoppedDelegateHandle;
	bool bIsTaskActive = false;
};
