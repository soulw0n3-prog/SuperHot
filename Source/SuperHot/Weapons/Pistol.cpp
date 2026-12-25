#include "Pistol.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/SphereComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "GeometryCollection/GeometryCollectionActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#include "Bullet.h"
#include "SuperHot/Player/PlayerCharacter.h" 
#include "SuperHot/Interfaces/ApplyDamageInterface.h"

APistol::APistol()
{
	PrimaryActorTick.bCanEverTick = false;

	PistolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PistolMesh"));
	RootComponent = PistolMesh;
	PistolMesh->SetSimulatePhysics(true);
	PistolMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	PistolMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	PistolMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));

	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(30.0f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	bIsFlyingState = false;

	Ammo = 6;
	PickupCooldownAfterDrop = 0.5f;
	LastDropTime = -100.0f;

	LastOwner = nullptr;
}
void APistol::Interact(AActor* Interactor)
{
	if (Interactor) 
	{
		if (APlayerCharacter* PlayerChar = Cast<APlayerCharacter>(Interactor))
		{
			WeaponHolder = PlayerChar->ArmSkeletalMesh;
			if (WeaponHolder)
			{
				PistolMesh->SetSimulatePhysics(false);
				PistolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

				FAttachmentTransformRules AttachRules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false);
				AttachToComponent(WeaponHolder, AttachRules, TEXT("PistolSocket"));

				AnimInstance = WeaponHolder->GetAnimInstance();
				if (AnimInstance)
				{
					if (PickupMontage)
					{
						AnimInstance->Montage_Play(PickupMontage);
					}
				}
				if (PickupSound)
				{
					float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
					FVector MuzzleLocation = PistolMesh->GetSocketLocation(TEXT("Muzzle"));

					UGameplayStatics::PlaySoundAtLocation(
						GetWorld(),
						PickupSound,
						MuzzleLocation,
						1.0f,
						RandomPitch,
						0.0f,
						PistolAttenuation
					);
				}
			}
		}
	}
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void APistol::PlayReadyToFireSound()
{
	if (ReadyToFireSound)
	{
		float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
		FVector MuzzleLocation = PistolMesh->GetSocketLocation(TEXT("Muzzle"));

		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			ReadyToFireSound,
			MuzzleLocation,
			1.0f,
			RandomPitch,
			0.0f,
			PistolAttenuation
		);
	}
}
void APistol::Drop(FVector ThrowVelocity)
{
	if (WeaponHolder || GetOwner())
	{
		LastOwner = GetOwner() ? GetOwner() : (WeaponHolder ? WeaponHolder->GetOwner() : nullptr);
		bIsFlyingState = true;

		FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
		DetachFromActor(DetachRules);

		SetActorEnableCollision(true);

		PistolMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		PistolMesh->SetNotifyRigidBodyCollision(true);
		PistolMesh->OnComponentHit.RemoveDynamic(this, &APistol::OnPistolHit);
		PistolMesh->OnComponentHit.AddDynamic(this, &APistol::OnPistolHit);
		PistolMesh->SetSimulatePhysics(true);
		PistolMesh->RecreatePhysicsState();
		PistolMesh->WakeAllRigidBodies();

		PistolMesh->AddImpulse(ThrowVelocity, NAME_None, true);
		FVector RandomAngularVelocity = FVector(FMath::FRandRange(-600.0f, -1200.0f), FMath::FRandRange(-100.0f, 100.0f), FMath::FRandRange(-100.0f, 100.0f));
		PistolMesh->AddAngularImpulseInDegrees(RandomAngularVelocity, NAME_None, true);

		if (ThrowSound)
		{
			float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
			FVector MuzzleLocation = PistolMesh->GetSocketLocation(TEXT("Muzzle"));

			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				ThrowSound,
				MuzzleLocation,
				1.0f,
				RandomPitch,
				0.0f,
				PistolAttenuation
			);
		}

		if (AnimInstance && ThrowMontage)
		{
			FAlphaBlendArgs BlendArgs;
			BlendArgs.BlendTime = 0.0f;
			FMontageBlendSettings InstantBlendSettings(BlendArgs);
			AnimInstance->Montage_PlayWithBlendSettings(ThrowMontage, InstantBlendSettings);
		}

		WeaponHolder = nullptr;
		AnimInstance = nullptr;
	}

	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	LastDropTime = GetWorld()->GetTimeSeconds();
	SetOwner(nullptr);
}
void APistol::OnPistolHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bIsFlyingState && OtherActor && OtherActor != this && OtherActor != LastOwner)
	{
		FVector CurrentVelocity = PistolMesh->GetComponentVelocity();
		FVector ImpactDir = CurrentVelocity.GetSafeNormal();

		if (IApplyDamageInterface* ApplyDamageInterface = Cast<IApplyDamageInterface>(OtherActor))
		{

			ApplyDamageInterface->ApplyDamage(FVector::ZeroVector, 0);

			bIsFlyingState = false;
			PistolMesh->OnComponentHit.RemoveDynamic(this, &APistol::OnPistolHit);

			ShatterPistol(Hit.ImpactPoint, Hit.Normal, ImpactDir);
			return;
		}
		else if (Ammo == -1)
		{
			ShatterPistol(Hit.ImpactPoint, Hit.Normal, ImpactDir);
			return;
		}

		if (PistolMesh->GetComponentVelocity().Size() < 50.0f)
		{
			bIsFlyingState = false;
			PistolMesh->OnComponentHit.RemoveDynamic(this, &APistol::OnPistolHit);
		}
	}
}
void APistol::ShatterPistol(const FVector& ImpactPoint, const FVector& HitNormal, const FVector& ThrowDirection)
{
	if (BrokenPistolCollection && GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		// Отодвигаем спавн на 5 см от тела бота по нормали, чтобы осколки не застряли внутри капсулы/меша
		FVector SpawnLocation = GetActorLocation() + (HitNormal * 5.0f);

		AGeometryCollectionActor* BrokenActor = GetWorld()->SpawnActor<AGeometryCollectionActor>(
			AGeometryCollectionActor::StaticClass(),
			SpawnLocation,
			GetActorRotation(),
			SpawnParams
		);

		if (BrokenActor && BrokenActor->GetGeometryCollectionComponent())
		{
			UGeometryCollectionComponent* GCComp = BrokenActor->GetGeometryCollectionComponent();
			GCComp->SetRestCollection(BrokenPistolCollection);

			// Настраиваем коллизию ДО включения физики: куски бьются о пол и стены, но не задевают бота и игрока
			GCComp->SetCollisionProfileName(TEXT("Ragdoll"));
			GCComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
			GCComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			GCComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

			GCComp->SetSimulatePhysics(true);
			GCComp->WakeAllRigidBodies();

			GCComp->ApplyExternalStrain(0, SpawnLocation, 200.0f, 1, 1.0f, 1000000.0f);

			GCComp->AddRadialImpulse(SpawnLocation, 80.0f, 220.0f, ERadialImpulseFalloff::RIF_Linear, true);

			FVector ForwardMomentum = (ThrowDirection * 180.0f) + FVector(0.0f, 0.0f, 140.0f);
			GCComp->AddImpulse(ForwardMomentum, NAME_None, true);

			BrokenActor->SetLifeSpan(3.0f);
		}
	}
	Destroy();
}
void APistol::Fire(const FVector& CameraLoc, const FRotator& CameraRot, bool isBot)
{
	FVector MuzzleLocation = PistolMesh->GetSocketLocation(TEXT("Muzzle"));
	FRotator MuzzleRotation = PistolMesh->GetSocketRotation(TEXT("Muzzle"));
	if (Ammo == 0)
	{
		Ammo--;

		if (NoAmmoSound)
		{
			float RandomPitch = FMath::FRandRange(0.95f, 1.05f);

			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				NoAmmoSound,
				MuzzleLocation,
				1.0f,
				RandomPitch,
				0.0f,
				PistolAttenuation
			);
		}
	}
	else if(Ammo > 0)
	{
		if (MuzzleFlashEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), MuzzleFlashEffect, MuzzleLocation, MuzzleRotation);
		}
		if (FireSound)
		{
			float RandomPitch = FMath::FRandRange(0.95f, 1.05f);

			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				FireSound,
				MuzzleLocation,
				1.0f,
				RandomPitch,
				0.0f,
				PistolAttenuation
			);
		}
		if (!isBot)
		{
			Ammo--;

			float TargetDistance = 15000.0f;
			FVector TraceEnd = CameraLoc + (CameraRot.Vector() * TargetDistance);

			FHitResult HitResult;
			FCollisionQueryParams TraceParams;
			TraceParams.AddIgnoredActor(this);
			TraceParams.AddIgnoredActor(GetAttachParentActor());

			FVector TargetPoint = TraceEnd;

			if (GetWorld()->LineTraceSingleByChannel(HitResult, CameraLoc, TraceEnd, ECC_Visibility, TraceParams))
			{
				TargetPoint = HitResult.ImpactPoint;
			}

			FRotator AdjustedBulletRotation = UKismetMathLibrary::FindLookAtRotation(MuzzleLocation, TargetPoint);


			float DistanceToTarget = FVector::Dist(CameraLoc, TargetPoint);
			float SafeDistanceThreshold = 120.0f;

			if (DistanceToTarget < SafeDistanceThreshold)
			{
				AdjustedBulletRotation = MuzzleRotation;
				GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Purple, FString::Printf(TEXT("<120")));
			}

			if (BulletClass && AnimInstance)
			{

				FActorSpawnParameters SpawnParams;
				SpawnParams.Owner = this;
				SpawnParams.Instigator = Cast<APawn>(GetOwner());
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				if (ABullet* SpawnedBullet = GetWorld()->SpawnActor<ABullet>(BulletClass, MuzzleLocation, AdjustedBulletRotation, SpawnParams))
				{
					GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Green, FString::Printf(TEXT("PlayerSpawn")));
					AnimInstance->Montage_Play(FireMontage);
				}
			}
		}
		else
		{
			if (BulletClass)
			{

				FActorSpawnParameters SpawnParams;
				SpawnParams.Owner = this;
				SpawnParams.Instigator = Cast<APawn>(GetOwner());
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				if (ABullet* SpawnedBullet = GetWorld()->SpawnActor<ABullet>(BulletClass, MuzzleLocation, MuzzleRotation, SpawnParams))
				{
					GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Green, FString::Printf(TEXT("Bot Barrel Fire (No Trace)")));
				}
			}
		}
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Highlight Pistol

void APistol::SetHighlight(bool bEnable)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, FString::Printf(TEXT("SetHighlight: %d"), bEnable));
	}

	if (!PistolMesh || !HighlightOverlayMaterial) return;

	if (GetOwner() != nullptr)
	{
		PistolMesh->SetOverlayMaterial(nullptr);
		return;
	}

	PistolMesh->SetOverlayMaterial(bEnable ? HighlightOverlayMaterial : nullptr);
}