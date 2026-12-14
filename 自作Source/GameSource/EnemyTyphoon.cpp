#include "Enemy/EnemyTyphoon.h"

#include "AIController.h"
#include "Actors/EnemyProjectileBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/EnemyAttackPatternComponent.h"
#include "Components/EnemyObjectSpawnComponent.h"
#include "Components/HealthManagerComponent.h"
#include "Components/SceneComponent.h"

AEnemyTyphoon::AEnemyTyphoon()
{
	PrimaryActorTick.bCanEverTick = true;

	EnemyAttackComponent = CreateDefaultSubobject<UEnemyAttackComponent>(TEXT("EnemyAttackComponent"));
	AttackPatternComponent = CreateDefaultSubobject<UEnemyAttackPatternComponent>(TEXT("AttackPatternComponent"));
	ObjectSpawnComponent = CreateDefaultSubobject<UEnemyObjectSpawnComponent>(TEXT("ObjectSpawnComponent"));
	ProjectileSpawnArea = CreateDefaultSubobject<USceneComponent>(TEXT("ProjectileSpawnArea"));
	ObjectSpawnArea = CreateDefaultSubobject<USceneComponent>(TEXT("ObjectSpawnArea"));

	ProjectileSpawnArea->SetupAttachment(RootComponent);
	ObjectSpawnArea->SetupAttachment(RootComponent);
}

void AEnemyTyphoon::BeginPlay()
{
	Super::BeginPlay();

	ObjectSpawnComponent->OnObjectSpawned.AddDynamic(this, &AEnemyTyphoon::OnObjectSpawned);
	AttackPatternComponent->ShotRequested.AddUObject(this, &AEnemyTyphoon::HandlePatternShot);

	CurrentPhese = EEnemyPhese::Stay;
	bIsPhaseDataReady = LoadPhaseData();

	if (!bIsPhaseDataReady)
	{
		UpdateBlackboardState();
		SetActorTickEnabled(false);
		return;
	}

	UpdatePhase();
}

void AEnemyTyphoon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopPhaseAttacks();
	Super::EndPlay(EndPlayReason);
}

void AEnemyTyphoon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ObjectSpawnArea->AddLocalRotation(FRotator(0.0f, RotationSpeed * DeltaTime, 0.0f));
}

bool AEnemyTyphoon::LoadPhaseData()
{
	if (!PhaseDataTable || PhaseDataTable->GetRowStruct() != FEnemyPhaseData::StaticStruct())
	{
		UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] Assign a DataTable with EnemyPhaseData rows. Enemy=%s"), *GetName());
		return false;
	}

	const FName RowNames[] = { TEXT("Phase1"), TEXT("Phase2"), TEXT("Phase3") };
	TArray<FEnemyPhaseData> LoadedRows;

	for (int32 i = 0; i < UE_ARRAY_COUNT(RowNames); ++i)
	{
		const FEnemyPhaseData* Row = PhaseDataTable->FindRow<FEnemyPhaseData>(RowNames[i], TEXT("TyphoonPhase"), false);
		if (!Row)
		{
			UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] Missing row: %s"), *RowNames[i].ToString());
			return false;
		}

		if (Row->HealthThreshold < 0.0f || Row->HealthThreshold > 1.0f || (i == 0 && !FMath::IsNearlyEqual(Row->HealthThreshold, 1.0f)) || (i > 0 && Row->HealthThreshold >= LoadedRows[i - 1].HealthThreshold))
		{
			UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] Invalid health threshold. Row=%s"), *RowNames[i].ToString());
			return false;
		}

		if (Row->ObjectCount < 0 || Row->SubEnemyCount < 0 || Row->StraightWindupTime < 0.0f || Row->HomingWindupTime < 0.0f || Row->PredictiveWindupTime < 0.0f)
		{
			UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] Counts and windup times must not be negative. Row=%s"), *RowNames[i].ToString());
			return false;
		}

		if (Row->StraightInterval < 0.0f || Row->PredictiveInterval < 0.0f || Row->HomingInterval < 0.0f || (Row->StraightInterval == 0.0f && Row->PredictiveInterval == 0.0f && Row->HomingInterval == 0.0f))
		{
			UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] Use nonnegative intervals and enable at least one attack. Row=%s"), *RowNames[i].ToString());
			return false;
		}

		const float BurstLength = (Row->HomingBurstCount - 1) * Row->HomingShotInterval;
		if (Row->HomingInterval > 0.0f && (Row->HomingBurstCount < 1 || Row->HomingShotInterval <= 0.0f || Row->HomingInterval <= BurstLength))
		{
			UE_LOG(LogTemp, Error, TEXT("[TyphoonPhase] HomingInterval must exceed the duration of a valid burst. Row=%s"), *RowNames[i].ToString());
			return false;
		}

		LoadedRows.Add(*Row);
	}

	PhaseDataRows = LoadedRows;
	return true;
}

bool AEnemyTyphoon::StartPhaseAttacks(AActor* TargetActor)
{
	if (bIsDead || !bIsPhaseDataReady || !IsValid(TargetActor)) {return false;}

	FEnemyAttackPatternSettings Settings;
	Settings.StraightWindupTime = CurrentPhaseData.StraightWindupTime;
	Settings.StraightInterval = CurrentPhaseData.StraightInterval;
	Settings.PredictiveWindupTime = CurrentPhaseData.PredictiveWindupTime;
	Settings.PredictiveInterval = CurrentPhaseData.PredictiveInterval;
	Settings.HomingWindupTime = CurrentPhaseData.HomingWindupTime;
	Settings.HomingInterval = CurrentPhaseData.HomingInterval;
	Settings.HomingBurstCount = CurrentPhaseData.HomingBurstCount;
	Settings.HomingShotInterval = CurrentPhaseData.HomingShotInterval;

	if (!AttackPatternComponent->StartPattern(TargetActor, Settings)) {return false;}

	//WindupTimeは、この攻撃パターン開始時の初回予告時間として使う
	if (Settings.StraightInterval > 0.0f)
	{
		PrepareProjectileAttack(EEnemyProjectileType::Straight);
	}

	if (Settings.PredictiveInterval > 0.0f)
	{
		PrepareProjectileAttack(EEnemyProjectileType::Predictive);
	}

	if (Settings.HomingInterval > 0.0f)
	{
		PrepareProjectileAttack(EEnemyProjectileType::Homing);
	}

	return AttackPatternComponent->IsPatternRunning();
}

void AEnemyTyphoon::StopPhaseAttacks()
{
	AttackPatternComponent->StopPattern();
}

UEnemyAttackPatternComponent* AEnemyTyphoon::GetAttackPatternComponent() const
{
	return AttackPatternComponent.Get();
}

void AEnemyTyphoon::HandlePatternShot(EEnemyProjectileType ProjectileType, AActor* TargetActor)
{
	FireProjectile(ProjectileType, TargetActor);
}

bool AEnemyTyphoon::PrepareProjectileAttack(EEnemyProjectileType ProjectileType)
{
	if (bIsDead || !bIsPhaseDataReady) {return false;}

	PreparedProjectileType = ProjectileType;
	OnAttackStarted();
	ReceiveProjectileAttackPrepared();
	return true;
}

bool AEnemyTyphoon::FireProjectile(EEnemyProjectileType ProjectileType, AActor* TargetActor)
{
	if (bIsDead || !bIsPhaseDataReady || !IsValid(TargetActor)) {return false;}

	AEnemyProjectileBase* Projectile = EnemyAttackComponent->FireProjectile(ProjectileType, TargetActor, ProjectileSpawnArea->GetComponentLocation());
	if (!IsValid(Projectile)) {return false;}

	PreparedProjectileType = ProjectileType;
	OnAttackFired();
	ReceiveProjectileAttackFired();
	return true;
}

void AEnemyTyphoon::FireStraightProjectile(AActor* TargetActor)
{
	FireProjectile(EEnemyProjectileType::Straight, TargetActor);
}

void AEnemyTyphoon::UpdateBlackboardState()
{
	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController) {return;}

	UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
	if (!Blackboard) {return;}

	Blackboard->SetValueAsBool(TEXT("IsDead"), bIsDead);

	int32 PhaseNumber = 0;
	if (bIsPhaseDataReady)
	{
		PhaseNumber = static_cast<int32>(CurrentPhese);
	}

	Blackboard->SetValueAsInt(TEXT("Phase"), PhaseNumber);
}

void AEnemyTyphoon::OnObjectSpawned(AActor* SpawnedActor)
{
	if (!IsValid(SpawnedActor)) {return;}

	SpawnedActor->AttachToComponent(ObjectSpawnArea, FAttachmentTransformRules::KeepWorldTransform);
}

void AEnemyTyphoon::UpdatePhase()
{
	if (!bIsPhaseDataReady) {return;}

	const float HealthPercent = FMath::Clamp(HealthComponent->GetHealthPercent(), 0.0f, 1.0f);
	int32 NewPhaseIndex = 0;

	for (int32 i = 1; i < PhaseDataRows.Num(); ++i)
	{
		if (HealthPercent <= PhaseDataRows[i].HealthThreshold)
		{
			NewPhaseIndex = i;
		}
	}

	const EEnemyPhese NewPhese = static_cast<EEnemyPhese>(NewPhaseIndex + 1);
	if (CurrentPhese == NewPhese) {return;}

	StopPhaseAttacks();
	CurrentPhese = NewPhese;
	CurrentPhaseData = PhaseDataRows[NewPhaseIndex];
	UpdateBlackboardState();

	UE_LOG(LogTemp, Display, TEXT("[TyphoonPhase] Enemy=%s Phase=%d HP=%.1f%%"), *GetName(), static_cast<int32>(CurrentPhese), HealthPercent * 100.0f);
}

void AEnemyTyphoon::SpawnObject(int32 SpawnCount)
{
	if (bIsDead || !bIsPhaseDataReady) {return;}

	ObjectSpawnComponent->AddObjects(SpawnCount, CurrentPhaseData.ObjectCount);
}

void AEnemyTyphoon::OnDamage()
{
	if (bIsDead || !bIsPhaseDataReady || HealthComponent->CurrentHP <= 0.0f) {return;}

	Super::OnDamage();
	UpdatePhase();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController) {return;}

	UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
	if (!Blackboard) {return;}

	const int32 CurrentCount = Blackboard->GetValueAsInt(TEXT("PendingSpawnCount"));
	const int32 MaximumPendingCount = CurrentPhaseData.ObjectCount;
	Blackboard->SetValueAsInt(TEXT("PendingSpawnCount"), FMath::Min(CurrentCount + 1, MaximumPendingCount));
}

void AEnemyTyphoon::OnDead()
{
	if (bIsDead) {return;}

	StopPhaseAttacks();

	AAIController* AIController = Cast<AAIController>(GetController());
	if (AIController)
	{
		UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
		if (Blackboard)
		{
			Blackboard->SetValueAsBool(TEXT("IsDead"), true);
			Blackboard->SetValueAsInt(TEXT("PendingSpawnCount"), 0);
		}
	}

	SetActorTickEnabled(false);
	ObjectSpawnComponent->DestroyAllObjects();
	Super::OnDead();
}
