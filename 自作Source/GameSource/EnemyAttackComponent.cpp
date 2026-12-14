#include "Components/EnemyAttackComponent.h"

#include "Actors/EnemyProjectileBase.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UEnemyAttackComponent::UEnemyAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AEnemyProjectileBase* UEnemyAttackComponent::FireStraightProjectile(AActor* TargetActor, const FVector& SpawnLocation)
{
	return FireProjectile(EEnemyProjectileType::Straight, TargetActor, SpawnLocation);
}

AEnemyProjectileBase* UEnemyAttackComponent::FireProjectile(EEnemyProjectileType ProjectileType, AActor* TargetActor, const FVector& SpawnLocation)
{
	if (!IsValid(TargetActor)) {return nullptr;}

	const TSubclassOf<AEnemyProjectileBase> ProjectileClass = GetProjectileClass(ProjectileType);
	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!ProjectileClass || !OwnerActor || !World) {return nullptr;}

	const AEnemyProjectileBase* ProjectileDefaults = ProjectileClass->GetDefaultObject<AEnemyProjectileBase>();
	const float ProjectileSpeed = ProjectileDefaults->GetProjectileSpeed();
	if (ProjectileSpeed <= KINDA_SMALL_NUMBER) {return nullptr;}

	const FVector AimLocation = CalculateAimLocation(ProjectileType, TargetActor, SpawnLocation, ProjectileSpeed);
	FVector FireDirection = AimLocation - SpawnLocation;
	if (FireDirection.IsNearlyZero())
	{
		FireDirection = OwnerActor->GetActorForwardVector();
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerActor;
	SpawnParameters.Instigator = Cast<APawn>(OwnerActor);
	//同時発射の弾によって発射位置が補正されない
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AEnemyProjectileBase* Projectile = World->SpawnActor<AEnemyProjectileBase>(ProjectileClass, SpawnLocation, FireDirection.Rotation(), SpawnParameters);
	if (!IsValid(Projectile)) {return nullptr;}

	IgnoreOwnProjectiles(Projectile);

	const bool bShouldHome = ProjectileType == EEnemyProjectileType::Homing;
	Projectile->InitializeProjectile(TargetActor, bShouldHome);
	return Projectile;
}

void UEnemyAttackComponent::IgnoreOwnProjectiles(AEnemyProjectileBase* NewProjectile)
{
	UPrimitiveComponent* NewCollision = Cast<UPrimitiveComponent>(NewProjectile->GetRootComponent());
	if (!NewCollision) {return;}

	//同じ弾だけを無視、プレイヤーや壁との衝突は維持する
	for (int32 i = ActiveProjectiles.Num() - 1; i >= 0; --i)
	{
		AEnemyProjectileBase* ExistingProjectile = ActiveProjectiles[i].Get();
		if (!IsValid(ExistingProjectile))
		{
			ActiveProjectiles.RemoveAtSwap(i);
			continue;
		}

		NewCollision->IgnoreActorWhenMoving(ExistingProjectile, true);
		UPrimitiveComponent* ExistingCollision = Cast<UPrimitiveComponent>(ExistingProjectile->GetRootComponent());
		if (ExistingCollision)
		{
			ExistingCollision->IgnoreActorWhenMoving(NewProjectile, true);
		}
	}

	ActiveProjectiles.Add(NewProjectile);
}

TSubclassOf<AEnemyProjectileBase> UEnemyAttackComponent::GetProjectileClass(EEnemyProjectileType ProjectileType) const
{
	switch (ProjectileType)
	{
	case EEnemyProjectileType::Straight:
		return StraightProjectileClass;
	case EEnemyProjectileType::Homing:
		return HomingProjectileClass;
	case EEnemyProjectileType::Predictive:
		return PredictiveProjectileClass;
	default:
		return nullptr;
	}
}

FVector UEnemyAttackComponent::CalculateAimLocation(EEnemyProjectileType ProjectileType, AActor* TargetActor, const FVector& SpawnLocation, float ProjectileSpeed) const
{
	const FVector TargetLocation = TargetActor->GetActorLocation();
	if (ProjectileType != EEnemyProjectileType::Predictive) {return TargetLocation;}

	//予測時間を制限、高速移動中でも狙いが遠方へ飛びすぎない
	const float DistanceToTarget = FVector::Dist(SpawnLocation, TargetLocation);
	const float EstimatedTravelTime = DistanceToTarget / ProjectileSpeed;
	const float PredictionTime = FMath::Clamp(EstimatedTravelTime * PredictionStrength, 0.0f, FMath::Max(MaxPredictionTime, 0.0f));
	return TargetLocation + TargetActor->GetVelocity() * PredictionTime;
}
