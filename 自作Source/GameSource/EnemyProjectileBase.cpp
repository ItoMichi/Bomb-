#include "Actors/EnemyProjectileBase.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemyProjectileBase::AEnemyProjectileBase()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);

	CollisionComponent->InitSphereRadius(20.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->SetSimulatePhysics(false);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
	ProjectileMovementComponent->InitialSpeed = 3000.0f;
	ProjectileMovementComponent->MaxSpeed = 3000.0f;
	ProjectileMovementComponent->Velocity = FVector::ForwardVector;
	ProjectileMovementComponent->ProjectileGravityScale = 0.0f;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->bInitialVelocityInLocalSpace = true;
	ProjectileMovementComponent->bIsHomingProjectile = false;
	ProjectileMovementComponent->bShouldBounce = false;
	ProjectileMovementComponent->bAutoActivate = true;
}

void AEnemyProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	//移動時の衝突判定から発射元を除外する
	AActor* OwnerActor = GetOwner();
	if (IsValid(OwnerActor))
	{
		CollisionComponent->IgnoreActorWhenMoving(OwnerActor, true);
	}

	CollisionComponent->OnComponentHit.AddDynamic(this, &AEnemyProjectileBase::OnProjectileHit);
	SetLifeSpan(FMath::Max(LifeTime, 0.1f));
}

void AEnemyProjectileBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(HomingTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AEnemyProjectileBase::InitializeProjectile(AActor* TargetActor, bool bShouldHome)
{
	UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Initialize Bullet=%s Requested=%d Target=%s Duration=%.2f Acceleration=%.1f"), *GetName(), static_cast<int32>(bShouldHome), *GetNameSafe(TargetActor), HomingDuration, HomingAcceleration);

	StopHoming();

	const float ProjectileSpeed = FMath::Max(ProjectileMovementComponent->InitialSpeed, 1.0f);
	ProjectileMovementComponent->MaxSpeed = ProjectileSpeed;
	ProjectileMovementComponent->Velocity = GetActorForwardVector() * ProjectileSpeed;
	ProjectileMovementComponent->UpdateComponentVelocity();

	if (!bShouldHome)
	{
		UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Skipped: Homing was not requested. Bullet=%s"), *GetName());
		return;
	}

	if (!IsValid(TargetActor) || !TargetActor->GetRootComponent())
	{
		UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Failed: Target or RootComponent is invalid. Bullet=%s"), *GetName());
		return;
	}

	if (HomingDuration <= 0.0f || HomingAcceleration <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Failed: Duration or Acceleration is zero. Bullet=%s"), *GetName());
		return;
	}

	ProjectileMovementComponent->HomingTargetComponent = TargetActor->GetRootComponent();
	ProjectileMovementComponent->HomingAccelerationMagnitude = HomingAcceleration;
	ProjectileMovementComponent->bIsHomingProjectile = true;

	GetWorldTimerManager().SetTimer(HomingTimerHandle, this, &AEnemyProjectileBase::StopHoming, HomingDuration, false);

	UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Enabled Bullet=%s TargetComponent=%s Speed=%.1f"), *GetName(), *GetNameSafe(TargetActor->GetRootComponent()), ProjectileSpeed);
}

float AEnemyProjectileBase::GetProjectileSpeed() const
{
	return ProjectileMovementComponent->InitialSpeed;
}

void AEnemyProjectileBase::StopHoming()
{
	if (ProjectileMovementComponent->bIsHomingProjectile)
	{
		UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Stopped Bullet=%s Age=%.3f"), *GetName(), GetGameTimeSinceCreation());
	}

	GetWorldTimerManager().ClearTimer(HomingTimerHandle);
	ProjectileMovementComponent->bIsHomingProjectile = false;
	ProjectileMovementComponent->HomingTargetComponent.Reset();
}

void AEnemyProjectileBase::OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bHasHit || OtherActor == this) {return;}
	if (IsValid(OtherActor) && OtherActor == GetOwner()) {return;}

	UE_LOG(LogTemp, Warning, TEXT("[HomingCheck] Hit Bullet=%s Other=%s Age=%.3f"), *GetName(), *GetNameSafe(OtherActor), GetGameTimeSinceCreation());

	bHasHit = true;
	StopHoming();
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMovementComponent->StopMovementImmediately();

	if (IsValid(OtherActor))
	{
		UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
	}

	ReceiveProjectileImpact(Hit);
	Destroy();
}
