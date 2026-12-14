// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BombProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

UCLASS()
class BOMBACTION_API ABombProjectile : public AActor
{
	GENERATED_BODY()

public:
	ABombProjectile();

	void InitializeProjectile(float InMaxTravelDistance);
	void PlayBombAttackEffect(const FHitResult& Hit);

	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void OnHitObject();
protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Projectile")
	float CollisionRadius = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Projectile")
	float ProjectileSpeed = 2000.0f;

	UPROPERTY(EditAnywhere, Category = "Projectile")
	float BombAttackPower = 1.0f;

public:
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY()
	FVector StartLocation = FVector::ZeroVector;
	float BombRange = 0.0f;
	bool bHasHit = false;

	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
};
