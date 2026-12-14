#include "Enemy/Tasks/BTT_RunTyphoonAttacks.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Components/EnemyAttackPatternComponent.h"
#include "Enemy/EnemyTyphoon.h"

UBTT_RunTyphoonAttacks::UBTT_RunTyphoonAttacks()
{
	NodeName = TEXT("Run Typhoon Attacks");
	bCreateNodeInstance = true;
	bNotifyTaskFinished = true;

	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTT_RunTyphoonAttacks, TargetActorKey), AActor::StaticClass());
	TargetActorKey.SelectedKeyName = TEXT("TargetActor");
}

void UBTT_RunTyphoonAttacks::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	const UBlackboardData* BlackboardAsset = GetBlackboardAsset();
	if (BlackboardAsset)
	{
		TargetActorKey.ResolveSelectedKey(*BlackboardAsset);
	}
}

EBTNodeResult::Type UBTT_RunTyphoonAttacks::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Blackboard) {return EBTNodeResult::Failed;}

	AEnemyTyphoon* Enemy = Cast<AEnemyTyphoon>(AIController->GetPawn());
	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));
	if (!IsValid(Enemy) || !IsValid(TargetActor)) {return EBTNodeResult::Failed;}
	if (!Enemy->StartPhaseAttacks(TargetActor)) {return EBTNodeResult::Failed;}

	ControlledEnemy = Enemy;
	ActivePattern = Enemy->GetAttackPatternComponent();
	ActiveOwnerComp = &OwnerComp;
	bIsTaskActive = true;
	StoppedDelegateHandle = ActivePattern->PatternStopped.AddUObject(this, &UBTT_RunTyphoonAttacks::HandlePatternStopped);

	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTT_RunTyphoonAttacks::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	StopAttacks();
	return EBTNodeResult::Aborted;
}

void UBTT_RunTyphoonAttacks::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	StopAttacks();
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

void UBTT_RunTyphoonAttacks::HandlePatternStopped()
{
	if (!bIsTaskActive || !ActiveOwnerComp.IsValid()) {return;}

	bIsTaskActive = false;
	FinishLatentTask(*ActiveOwnerComp.Get(), EBTNodeResult::Failed);
}

void UBTT_RunTyphoonAttacks::StopAttacks()
{
	bIsTaskActive = false;

	if (ActivePattern.IsValid())
	{
		ActivePattern->PatternStopped.Remove(StoppedDelegateHandle);
	}

	AEnemyTyphoon* Enemy = ControlledEnemy.Get();
	ControlledEnemy.Reset();
	ActivePattern.Reset();
	ActiveOwnerComp.Reset();
	StoppedDelegateHandle.Reset();

	if (IsValid(Enemy))
	{
		Enemy->StopPhaseAttacks();
	}
}
