#include "GlassPanel.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCollection/GeometryCollectionActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraShakeBase.h"

AGlassPanel::AGlassPanel()
{
	PrimaryActorTick.bCanEverTick = false;

	GlassMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlassMesh"));
	RootComponent = GlassMesh;
	GlassMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AGlassPanel::ApplyDamage(FVector PunchImpulse, int Damage, FName HitBoneName)
{
	if (bIsBroken) return;
	bIsBroken = true;

	if (GlassBreakCameraShake && GetWorld())
	{
		UGameplayStatics::PlayWorldCameraShake(
			GetWorld(),
			GlassBreakCameraShake,
			GetActorLocation(),
			200.0f,
			800.0f,
			1.0f
		);
	}

	if (ShatterSound && GetWorld())
	{
		float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			ShatterSound,
			GetActorLocation(),
			1.0f,
			RandomPitch,
			0.0f,
			GlassAttenuation
		);
	}

	if (BrokenGlassCollection && GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AGeometryCollectionActor* BrokenActor = GetWorld()->SpawnActor<AGeometryCollectionActor>(
			AGeometryCollectionActor::StaticClass(),
			GetActorLocation(),
			GetActorRotation(),
			SpawnParams
		);

		if (BrokenActor && BrokenActor->GetGeometryCollectionComponent())
		{
			BrokenActor->SetActorScale3D(GetActorScale3D());

			UGeometryCollectionComponent* GCComp = BrokenActor->GetGeometryCollectionComponent();
			GCComp->SetRestCollection(BrokenGlassCollection);

			GCComp->SetCollisionProfileName(TEXT("Ragdoll"));
			GCComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
			GCComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			GCComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

			GCComp->SetSimulatePhysics(true);
			GCComp->WakeAllRigidBodies();

			FVector HitDir = PunchImpulse.IsNearlyZero() ? GetActorRightVector() : PunchImpulse.GetSafeNormal();
			FVector Center = GetActorLocation();

			GCComp->ApplyExternalStrain(0, Center, 500.0f, 1, 1.0f, 1000000.0f);
			GCComp->AddRadialImpulse(Center, 150.0f, 250.0f, ERadialImpulseFalloff::RIF_Linear, true);
			GCComp->AddImpulse((HitDir * 350.0f) + FVector(0.0f, 0.0f, 100.0f), NAME_None, true);

			BrokenActor->SetLifeSpan(4.0f);
		}
	}

	Destroy();
}