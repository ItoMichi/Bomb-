#pragma once

#define ECC_Enemy ECC_GameTraceChannel1

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "EnemyBase.generated.h"

class UMeshComponent;
class UGeometryCollectionComponent;
class UHealthManagerComponent;
class UDestructionComponent;
class USceneComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAttackStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAttackFired);

UCLASS()
class BOMBACTION_API AEnemyBase : public APawn
{
	GENERATED_BODY()

public:
	AEnemyBase();

	//攻撃準備通知
	UPROPERTY(BlueprintAssignable, Category = "Enemy|Attack")
	FOnAttackStarted AttackStarted;

	//攻撃直後通知
	UPROPERTY(BlueprintAssignable, Category = "Enemy|Attack")
	FOnAttackFired AttackFired;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UGeometryCollectionComponent* Geometry;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthManagerComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UDestructionComponent* DestructionComponent;

	UPROPERTY()
	USceneComponent* SceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destruction")
	bool bIsDead = false;

	UFUNCTION()
	virtual void OnDamage();

	UFUNCTION()
	virtual void OnDead();

	void OnAttackStarted();
	void OnAttackFired();
};
