// Fill out your copyright notice in the Description page of Project Settings.

#include "Actors/BombProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/HealthManagerComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

ABombProjectile::ABombProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	//当たり判定
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);

	Collision->InitSphereRadius(CollisionRadius);
	Collision->SetCollisionProfileName(TEXT("BlockAll"));
	Collision->OnComponentHit.AddDynamic(this, &ABombProjectile::OnHit);

	//見た目
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	//移動
	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	Movement->InitialSpeed = ProjectileSpeed;
	Movement->MaxSpeed = ProjectileSpeed;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
	Movement->ProjectileGravityScale = 0.0f;
}

void ABombProjectile::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
}

void ABombProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float CurrentDistance = FVector::Dist(StartLocation, GetActorLocation());

	if (CurrentDistance >= BombRange)
	{
		Destroy();
	}
}

void ABombProjectile::InitializeProjectile(float InMaxTravelDistance)
{
	BombRange = InMaxTravelDistance;
}

void ABombProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bHasHit || OtherActor == this) {return;}
	if (IsValid(OtherActor) && OtherActor == GetOwner()) {return;}

	//同じ弾の二重処理防止
	bHasHit = true;
	if (IsValid(OtherActor))
	{
		UHealthManagerComponent* const TargetHealthComponent = OtherActor->FindComponentByClass<UHealthManagerComponent>();
		if (TargetHealthComponent)
		{
			TargetHealthComponent->Damage(BombAttackPower);
		}
	}

	PlayBombAttackEffect(Hit);

	Destroy();
}

void ABombProjectile::PlayBombAttackEffect(const FHitResult& Hit)
{
	OnHitObject();
}
