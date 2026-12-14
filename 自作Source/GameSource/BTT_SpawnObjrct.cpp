#include "Enemy/Tasks/BTT_SpawnObjrct.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Enemy/EnemyTyphoon.h"

UBTT_SpawnObject::UBTT_SpawnObject()
{
	NodeName = TEXT("Spawn Object");
}

EBTNodeResult::Type UBTT_SpawnObject::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Blackboard) {return EBTNodeResult::Failed;}

	AEnemyTyphoon* EnemyTyphoon = Cast<AEnemyTyphoon>(AIController->GetPawn());
	if (!IsValid(EnemyTyphoon)) {return EBTNodeResult::Failed;}

	const int32 PendingCount = Blackboard->GetValueAsInt(TEXT("PendingSpawnCount"));
	if (PendingCount <= 0) {return EBTNodeResult::Failed;}

	//1回の実行で1件、次までの間隔はBTで調整
	Blackboard->SetValueAsInt(TEXT("PendingSpawnCount"), PendingCount - 1);
	EnemyTyphoon->SpawnObject(1);
	return EBTNodeResult::Succeeded;
}
