#include "Enemy/EnemyAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!BehaviorTree || !RunBehaviorTree(BehaviorTree)) {return;}

	SetPlayer();

	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();
	if (!BlackboardComponent) {return;}
	if (BlackboardComponent->GetValueAsObject(TEXT("TargetActor"))) {return;}

	GetWorldTimerManager().SetTimer(PlayerSearchTimerHandle, this, &AEnemyAIController::SetPlayer, 0.1f, true);
}

void AEnemyAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(PlayerSearchTimerHandle);
	Super::OnUnPossess();
}

void AEnemyAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PlayerSearchTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AEnemyAIController::SetPlayer()
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();

	if (!PlayerPawn || !BlackboardComponent) {return;}

	BlackboardComponent->SetValueAsObject(TEXT("TargetActor"), PlayerPawn);
	GetWorldTimerManager().ClearTimer(PlayerSearchTimerHandle);
}
