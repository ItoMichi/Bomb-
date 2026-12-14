#include "Enemy/Tasks/BTT_FireProjectile.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Enemy/EnemyTyphoon.h"

UBTT_FireProjectile::UBTT_FireProjectile()
{
	NodeName = TEXT("Fire Projectile");

	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTT_FireProjectile, TargetActorKey), AActor::StaticClass());
	TargetActorKey.SelectedKeyName = TEXT("TargetActor");
}

void UBTT_FireProjectile::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	const UBlackboardData* BlackboardAsset = GetBlackboardAsset();
	if (!BlackboardAsset) {return;}

	TargetActorKey.ResolveSelectedKey(*BlackboardAsset);
}

EBTNodeResult::Type UBTT_FireProjectile::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!AIController || !Blackboard) {return EBTNodeResult::Failed;}

	AEnemyTyphoon* Enemy = Cast<AEnemyTyphoon>(AIController->GetPawn());
	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	if (!IsValid(Enemy) || !IsValid(TargetActor)) {return EBTNodeResult::Failed;}

	bool bSucceeded = false;

	if (TaskAction == EEnemyProjectileTaskAction::Prepare)
	{
		bSucceeded = Enemy->PrepareProjectileAttack(ProjectileType);
	}
	else
	{
		bSucceeded = Enemy->FireProjectile(ProjectileType, TargetActor);
	}

	if (bSucceeded) {return EBTNodeResult::Succeeded;}

	return EBTNodeResult::Failed;
}
