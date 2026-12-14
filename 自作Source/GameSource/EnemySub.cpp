#include "Enemy/EnemySub.h"
#include "Actors/EnemyProjectileBase.h"
#include "Components/EnemyAttackComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemySub::AEnemySub()
{
	EnemyAttackComponent = CreateDefaultSubobject<UEnemyAttackComponent>(TEXT("EnemyAttackComponent"));
	ProjectileSpawnArea = CreateDefaultSubobject<USceneComponent>(TEXT("ProjectileSpawnArea"));
	ProjectileSpawnArea->SetupAttachment(RootComponent);
}

void AEnemySub::BeginPlay()
{
	Super::BeginPlay();

	AttackTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	NextAttack();
}

void AEnemySub::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(AttackIntervalTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackDelayTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AEnemySub::FireStraightProjectile(AActor* TargetActor)
{
	TryFireStraightProjectile(TargetActor);
}

bool AEnemySub::TryFireStraightProjectile(AActor* TargetActor)
{
	if (!EnemyAttackComponent || !ProjectileSpawnArea) {return false;}

	AEnemyProjectileBase* const Projectile = EnemyAttackComponent->FireStraightProjectile(TargetActor, ProjectileSpawnArea->GetComponentLocation());
	return IsValid(Projectile);
}

void AEnemySub::NextAttack()
{
	if (bIsDead) {return;}
	GetWorldTimerManager().SetTimer(AttackIntervalTimerHandle, this, &AEnemySub::BeginAttack, AttackInterval, false);
}

void AEnemySub::BeginAttack()
{
	if (bIsDead) {return;}

	GetWorldTimerManager().SetTimer(AttackDelayTimerHandle, this, &AEnemySub::Attack, AttackDelay, false);
	OnAttackStarted();
}

void AEnemySub::Attack()
{
	if (bIsDead) {return;}

	//攻撃実行
	if (TryFireStraightProjectile(AttackTarget.Get()))
	{
		OnAttackFired();
	}

	//次の攻撃予約
	NextAttack();
}

void AEnemySub::OnDamage()
{
	Super::OnDamage();
}

void AEnemySub::OnDead()
{
	if (bIsDead) {return;}
	GetWorldTimerManager().ClearTimer(AttackIntervalTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackDelayTimerHandle);
	Super::OnDead();
}
