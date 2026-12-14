#include "Enemy/EnemyBase.h"
#include "Components/DestructionComponent.h"
#include "Components/HealthManagerComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "GeometryCollection/GeometryCollectionComponent.h"

AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = false;

	//コンポーネント生成
	SceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneComponent"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Geometry = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("Geometry"));
	HealthComponent = CreateDefaultSubobject<UHealthManagerComponent>(TEXT("HealthComponent"));
	DestructionComponent = CreateDefaultSubobject<UDestructionComponent>(TEXT("DestructionComponent"));

	//コンポーネント構成
	SetRootComponent(SceneComponent);
	Mesh->SetupAttachment(SceneComponent);
	Geometry->SetupAttachment(SceneComponent);
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	//ダメージイベント登録
	HealthComponent->OnDead.AddDynamic(this, &AEnemyBase::OnDead);
	HealthComponent->OnDamage.AddDynamic(this, &AEnemyBase::OnDamage);

	//破壊処理初期化
	Mesh->SetCollisionObjectType(ECC_Enemy);
	DestructionComponent->Initialize(Mesh, Geometry);
}

void AEnemyBase::OnDamage()
{
}

void AEnemyBase::OnDead()
{
	if (bIsDead) {return;}

	bIsDead = true;
	DestructionComponent->Destruction();
}

void AEnemyBase::OnAttackStarted()
{
	if (bIsDead) {return;}
	AttackStarted.Broadcast();
}

void AEnemyBase::OnAttackFired()
{
	if (bIsDead) {return;}
	AttackFired.Broadcast();
}
