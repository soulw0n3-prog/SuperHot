#include "Bullet.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"


#include "SuperHot/Interfaces/ApplyDamageInterface.h"
#include "SuperHot/Interfaces/InteractInterface.h"
#include "SuperHot/Interfaces/PlayerInterface.h"

ABullet::ABullet()
{
	PrimaryActorTick.bCanEverTick = false;

	BaseSpeed = 4000.0f;

	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->InitSphereRadius(5.0f);
	CollisionComp->SetCollisionProfileName(TEXT("Projectile"));
	CollisionComp->OnComponentHit.AddDynamic(this, &ABullet::OnBulletHit);
	RootComponent = CollisionComp;

	BulletMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BulletMesh"));
	BulletMesh->SetupAttachment(RootComponent);
	BulletMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComp;

	ProjectileMovement->InitialSpeed = BaseSpeed;
	ProjectileMovement->MaxSpeed = BaseSpeed;

	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.0f;

	TrailComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailComponent"));
	TrailComponent->SetupAttachment(BulletMesh);

	CollisionComp->SetNotifyRigidBodyCollision(true);
	CollisionComp->BodyInstance.bUseCCD = true;
}

void ABullet::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Shooter = GetInstigator())
	{

		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("Bullet spawned! Shooter is: %s"), *Shooter->GetName()));
		if (CollisionComp)
		{
			CollisionComp->IgnoreActorWhenMoving(Shooter, true);

			if (ACharacter* ShooterCharacter = Cast<ACharacter>(Shooter))
			{
				if (UCapsuleComponent* Capsule = ShooterCharacter->GetCapsuleComponent())
				{
					Capsule->IgnoreActorWhenMoving(this, true);
				}
			}


			if (AActor* Gun = GetOwner())
			{
				CollisionComp->IgnoreActorWhenMoving(Gun, true);

				TWeakObjectPtr<USphereComponent> WeakCollision = CollisionComp;
				TWeakObjectPtr<AActor> WeakGun = Gun;
				GetWorldTimerManager().SetTimerForNextTick([WeakCollision, WeakGun]()
					{
						if (WeakCollision.IsValid() && WeakGun.IsValid())
						{
							WeakCollision->IgnoreActorWhenMoving(WeakGun.Get(), false);
						}
					});
			}
		}
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("CRITICAL ERROR: Shooter (Instigator) is NULL!"));
	}

	SetLifeSpan(15.0f);
}

void ABullet::OnBulletHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!OtherActor || OtherActor == this || OtherActor == GetInstigator() || OtherActor->GetOwner() == GetInstigator())
	{
		return;
	}

	if (CollisionComp)
	{
		CollisionComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	FVector BulletDir = ProjectileMovement ? ProjectileMovement->Velocity.GetSafeNormal() : FVector::ZeroVector;

	if (IApplyDamageInterface* ApplyDamageable = Cast<IApplyDamageInterface>(OtherActor))
	{
		ApplyDamageable->ApplyDamage(BulletDir, 3, Hit.BoneName);

	}
	else if (IPlayerInterface* Player = Cast<IPlayerInterface>(OtherActor))
	{
		Player->Death();
	}
	else if (IInteractInterface* InteractableItem = Cast<IInteractInterface>(OtherActor))
	{
		AActor* ItemOwner = OtherActor->GetOwner();
		IApplyDamageInterface* OwnerDamageable = Cast<IApplyDamageInterface>(ItemOwner);

		if (ItemOwner && OwnerDamageable && OwnerDamageable->GetCurrentWeapon())
		{
			if (ItemOwner != GetInstigator())
			{
				OwnerDamageable->ApplyDamage(BulletDir, 3, NAME_None);
			}
		}
		else
		{
			InteractableItem->ShatterPistol(Hit.ImpactPoint, Hit.Normal, BulletDir);
		}
	}
	else
	{
		if (HitParticles)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				HitParticles,
				Hit.ImpactPoint + (Hit.ImpactNormal * 2.0f),
				Hit.ImpactNormal.Rotation(),
				FVector(1.0f),
				true,
				true
			);
		}
		if (HitTriangleMesh && OtherComp)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			FVector SpawnLoc = Hit.ImpactPoint + (Hit.ImpactNormal * 0.3f);

			// 1. Базовый поворот: ось Z смотрит строго по нормали поверхности
			FQuat BaseQuat = UKismetMathLibrary::MakeRotFromZ(Hit.ImpactNormal).Quaternion();

			// 2. Случайный поворот строго вокруг оси нормали (от 0 до 360 градусов)
			float RandomAngleRad = FMath::DegreesToRadians(FMath::FRandRange(0.0f, 360.0f));
			FQuat SpinQuat = FQuat(Hit.ImpactNormal, RandomAngleRad);

			// 3. Объединяем повороты
			FRotator TriangleRot = (SpinQuat * BaseQuat).Rotator();

			AStaticMeshActor* TriangleActor = GetWorld()->SpawnActor<AStaticMeshActor>(SpawnLoc, TriangleRot, SpawnParams);
			if (TriangleActor)
			{
				TriangleActor->SetMobility(EComponentMobility::Movable);
				if (UStaticMeshComponent* MeshComp = TriangleActor->GetStaticMeshComponent())
				{
					MeshComp->SetStaticMesh(HitTriangleMesh);
					MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					MeshComp->SetCastShadow(false);
				}

				TriangleActor->AttachToComponent(OtherComp, FAttachmentTransformRules::KeepWorldTransform, Hit.BoneName);
				TriangleActor->SetLifeSpan(3.0f);
			}
		}
	}

	Destroy();
}