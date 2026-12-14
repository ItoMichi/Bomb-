#include "Components/DestructionComponent.h"
#include "Components/MeshComponent.h"
#include "Field/FieldSystemObjects.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionSimulationTypes.h"

UDestructionComponent::UDestructionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDestructionComponent::BeginPlay()
{
	Super::BeginPlay();
	Owner = GetOwner();
}

void UDestructionComponent::Initialize(UMeshComponent* MeshActor, UGeometryCollectionComponent* GeometryActor)
{
	Mesh = MeshActor;
	Geometry = GeometryActor;
	if (!Mesh || !Geometry) {return;}

	//破壊前は通常Meshのみ表示
	Geometry->SetVisibility(false);
	Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Geometry->SetSimulatePhysics(false);
}

void UDestructionComponent::Destruction()
{
	if (!Mesh || !Geometry || !Owner) {return;}

	//通常MeshからGeometry Collectionへ切り替え
	Mesh->SetVisibility(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Geometry->SetVisibility(true);
	Geometry->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Geometry->SetCollisionResponseToChannel(ECC_Pawn, ECollisionResponse::ECR_Ignore);
	Geometry->SetSimulatePhysics(true);

	//破壊用Strainを適用
	const FVector Center = Geometry->GetComponentLocation();
	URadialFalloff* const StrainField = NewObject<URadialFalloff>(this);
	StrainField->SetRadialFalloff(Strain, 0.0f, 1.0f, 0.0f, DestructionRadius, Center, Field_FallOff_None);
	Geometry->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_ExternalClusterStrain, nullptr, StrainField);

	//破片へ放射状速度を適用
	URadialVector* const VelocityField = NewObject<URadialVector>(this);
	VelocityField->SetRadialVector(DestructionVelocity, Center);
	Geometry->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_LinearVelocity, nullptr, VelocityField);

	Owner->GetWorldTimerManager().SetTimer(DestroyTimerHandle, this, &UDestructionComponent::DestroyOwner, DestroyDelay, false);
}

void UDestructionComponent::DestroyOwner()
{
	if (!Owner) {return;}
	Owner->Destroy();
}
