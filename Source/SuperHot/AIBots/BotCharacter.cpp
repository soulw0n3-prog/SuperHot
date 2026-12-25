#include "SuperHot/AIBots/BotCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "SuperHot/Weapons/Pistol.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundBase.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "GeometryCollection/GeometryCollectionActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "BehaviorTree/BehaviorTree.h"

#include "SuperHot/Interfaces/PlayerInterface.h"
#include "SuperHot/Interfaces/WeaponInterface.h"

ABotCharacter::ABotCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	WalkSpeed = 450.0f;
	Health = 3;
	bIsRightHook = true;

	CurrentState = EBotState::Idle;
	CurrentWeapon = nullptr;

	LastHitTime = 0.0f;
	PunchCheckDuration = 0.3f;

	bSpawnWithWeapon = false;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bUseControllerDesiredRotation = true;
		GetCharacterMovement()->bOrientRotationToMovement = false;
		GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// PossessedBy

void ABotCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AAIController* AIC = Cast<AAIController>(NewController))
	{
		if (UBehaviorTree* SelectedBT = GetBehaviorTreeForRole())
		{
			AIC->RunBehaviorTree(SelectedBT);

			if (UBlackboardComponent* BB = AIC->GetBlackboardComponent())
			{
				BB->SetValueAsVector(TEXT("GuardLocation"), GetGuardPostLocation());
			}
		}
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Tick

void ABotCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentState == EBotState::Dead && MeshComp)
	{
		const TArray<FName>& BoneNames = MeshComp->GetAllSocketNames();
		for (const FName& BoneName : BoneNames)
		{
			if (MeshComp->IsSimulatingPhysics(BoneName))
			{
				FVector Vel = MeshComp->GetPhysicsLinearVelocity(BoneName);
				bool bModified = false;
				if (Vel.Z > 120.0f)
				{
					Vel.Z = 120.0f;
					bModified = true;
				}

				if (Vel.SizeSquared() > 350.0f * 350.0f)
				{
					Vel = Vel.GetClampedToMaxSize(350.0f);
					bModified = true;
				}

				if (bModified)
				{
					MeshComp->SetPhysicsLinearVelocity(Vel, false, BoneName);
				}
			}
		}
	}

	if (HasWeapon())
	{
		AAIController* AIC = Cast<AAIController>(GetController());
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		APistol* BotPistol = Cast<APistol>(CurrentWeapon);

		if (AIC && PlayerPawn && MeshComp && BotPistol && AIC->GetBlackboardComponent())
		{
			FVector MuzzleLocation = BotPistol->PistolMesh ? BotPistol->PistolMesh->GetSocketLocation(TEXT("Muzzle")) : GetActorLocation();
			const float BulletSpeed = 2000.0f;

			FVector PlayerLocation = PlayerPawn->GetActorLocation();
			FVector PlayerVelocity = PlayerPawn->GetVelocity();

			float Distance = FVector::Dist(MuzzleLocation, PlayerLocation);
			float TimeToTarget = (BulletSpeed > 0.0f) ? (Distance / BulletSpeed) : 0.0f;

			FVector PredictedLocation = PlayerLocation + (PlayerVelocity * TimeToTarget) + FVector(0.0f, 0.0f, 30.0f);

			AIC->GetBlackboardComponent()->SetValueAsVector(TEXT("PredictedAimLocation"), PredictedLocation);

			FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(MuzzleLocation, PredictedLocation);

			FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(LookAtRot, GetActorRotation());

			AimPitchAngle = FMath::FInterpTo(AimPitchAngle, DeltaRot.Pitch, DeltaTime, 15.0f);
		}
	}
	else
	{
		AimPitchAngle = FMath::FInterpTo(AimPitchAngle, 0.0f, DeltaTime, 10.0f);
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// BeginPlay

void ABotCharacter::BeginPlay()
{
	Super::BeginPlay();

	MeshComp = GetMesh();

	SpawnPostLocation = GetActorLocation();

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}

	if (MeshComp && MeshComp->GetSkeletalMeshAsset() && FracturedLimbs.Num() > 0)
	{
		const FReferenceSkeleton& RefSkel = MeshComp->GetSkeletalMeshAsset()->GetRefSkeleton();

		for (const auto& Pair : FracturedLimbs)
		{
			FName BoneName = Pair.Key;
			int32 BoneIndex = RefSkel.FindBoneIndex(BoneName);
			if (BoneIndex == INDEX_NONE) continue;

			FQuat RefBoneComponentQuat = RefSkel.GetRefBonePose()[BoneIndex].GetRotation();
			int32 ParentIdx = RefSkel.GetParentIndex(BoneIndex);
			while (ParentIdx != INDEX_NONE)
			{
				RefBoneComponentQuat = RefSkel.GetRefBonePose()[ParentIdx].GetRotation() * RefBoneComponentQuat;
				ParentIdx = RefSkel.GetParentIndex(ParentIdx);
			}

			LimbRotationOffsets.Add(BoneName, RefBoneComponentQuat.Inverse());
		}
	}

	if (bSpawnWithWeapon && StartingWeaponClass && MeshComp && GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AActor* SpawnedWeapon = GetWorld()->SpawnActor<AActor>(
			StartingWeaponClass,
			MeshComp->GetSocketLocation(TEXT("PistolSocket")),
			MeshComp->GetSocketRotation(TEXT("PistolSocket")),
			SpawnParams
		);

		EquipWeapon(SpawnedWeapon);

		if (SpawnedWeapon && TakePistolMontage && MeshComp)
		{
			if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
			{
				AnimInstance->Montage_Play(TakePistolMontage);
			}
		}
	}

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// SetBotState

void ABotCharacter::SetBotState(EBotState NewState)
{
	if (CurrentState == EBotState::Dead) return;
	CurrentState = NewState;

	AAIController* AIC = Cast<AAIController>(GetController());
	if (AIC && AIC->GetBlackboardComponent())
	{
		AIC->GetBlackboardComponent()->SetValueAsEnum(TEXT("BotState"), static_cast<uint8>(CurrentState));
	}

	switch (CurrentState)
	{
	case EBotState::Idle:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Idle")));
		GetCharacterMovement()->StopMovementImmediately();
		break;

	case EBotState::Moving:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Moving")));
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		GetWorldTimerManager().ClearTimer(PunchCheckTimerHandle);
		break;

	case EBotState::Attacking:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Attacking")));
		GetCharacterMovement()->StopMovementImmediately();
		break;

	case EBotState::Stunned:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Stunned")));
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		break;

	case EBotState::PickingUpGun:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("PickingUpGun")));
		GetCharacterMovement()->StopMovementImmediately();
		break;

	case EBotState::Shooting:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Shooting")));
		//GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * 0.5f;
		break;

	case EBotState::Dead:
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, FString::Printf(TEXT("Dead")));
		break;
	}
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Get Damage | Death

void ABotCharacter::ApplyDamage(FVector HitDirection, int Damage, FName HitBoneName)
{
	if (Health <= 0) return;

	GetWorldTimerManager().ClearTimer(PunchCheckTimerHandle);

	bUseControllerRotationYaw = false;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bUseControllerDesiredRotation = false;
		GetCharacterMovement()->bOrientRotationToMovement = true;
	}

	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		AIC->ClearFocus(EAIFocusPriority::Gameplay);
	}

	AActor* WeaponToClear = CurrentWeapon;

	if (!WeaponToClear && CurrentState == EBotState::PickingUpGun)
	{
		AAIController* AIC = Cast<AAIController>(GetController());
		if (AIC && AIC->GetBlackboardComponent())
		{
			WeaponToClear = Cast<AActor>(AIC->GetBlackboardComponent()->GetValueAsObject(TEXT("WeaponActor")));
		}
	}

	if (WeaponToClear && WeaponToClear->GetOwner() == this)
	{
		if (WeaponToClear == CurrentWeapon)
		{
			FVector ThrowDir = GetActorForwardVector();
			FVector DropImpulse = (ThrowDir * 300.0f) + FVector(0.0f, 0.0f, 400.0f);

			if (IInteractInterface* InteractableWeapon = Cast<IInteractInterface>(WeaponToClear))
			{
				InteractableWeapon->Drop(DropImpulse);
			}
		}
		else
		{
			WeaponToClear->SetOwner(nullptr);
		}

		CurrentWeapon = nullptr;
		UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
		if (AnimInstance)
		{
			AnimInstance->Montage_Stop(0.1f, PickUpPistolMontage);
			AnimInstance->Montage_Stop(0.1f, TakePistolMontage);
		}
	}

	FVector CleanDirection = HitDirection.GetSafeNormal();

	Health -= Damage;
	if (HitShardsEffect && MeshComp)
	{
		FName TargetBone = (HitBoneName != NAME_None) ? HitBoneName : TEXT("Hips");
		FVector SpawnLocation = MeshComp->GetBoneLocation(TargetBone);
		FRotator SpawnRotation = CleanDirection.Rotation();

		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), HitShardsEffect, SpawnLocation, SpawnRotation);
	}

	if (Health <= 0)
	{
		SetBotState(EBotState::Dead);
		SetHighlight(false);

		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		GetCharacterMovement()->SetComponentTickEnabled(false);

		if (MeshComp)
		{
			ShatterBone(HitBoneName, CleanDirection);

			if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
			{
				AnimInst->StopAllMontages(0.0f);
			}

			MeshComp->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

			MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
			MeshComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
			MeshComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			MeshComp->SetCollisionResponseToChannel(ECC_Destructible, ECR_Ignore);

			MeshComp->SetSimulatePhysics(true);
			MeshComp->SetAllBodiesSimulatePhysics(true);
			MeshComp->WakeAllRigidBodies();

			MeshComp->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
			MeshComp->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);


			FName TargetPhysicsBone = (HitBoneName != NAME_None && !MeshComp->IsBoneHiddenByName(HitBoneName))
				? HitBoneName
				: TEXT("Spine1");

			MeshComp->AddImpulse(CleanDirection * 220.0f, TargetPhysicsBone, true);
		}

		if (DieSound)
		{
			float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
			UGameplayStatics::PlaySoundAtLocation(GetWorld(), DieSound, GetActorLocation(), 1.0f, RandomPitch, 0.0f, BotAttenuation);
		}

		SetLifeSpan(5.0f);
	}
	else
	{
		SetBotState(EBotState::Stunned);
		LastHitTime = GetWorld()->GetTimeSeconds();

		if (MeshComp && HitReactionMontage)
		{
			UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
			if (AnimInstance)
			{
				GetCharacterMovement()->StopMovementImmediately();
				GetCharacterMovement()->DisableMovement();
				AnimInstance->Montage_Play(HitReactionMontage);
			}
		}

		if (HitSound)
		{
			float RandomPitch = FMath::FRandRange(0.95f, 1.05f);
			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				HitSound,
				GetActorLocation(),
				1.0f,
				RandomPitch,
				0.0f,
				BotAttenuation
			);
		}
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Shatter Bot

void ABotCharacter::ShatterBone(FName HitBoneName, FVector PunchImpulse)
{
	if (HitBoneName == NAME_None || !MeshComp || !GetWorld()) return;

	FName RootLimbBone = NAME_None;
	FString BoneStr = HitBoneName.ToString();

	if (BoneStr.Contains(TEXT("LeftShoulder")) || BoneStr.Contains(TEXT("LeftArm")) || BoneStr.Contains(TEXT("LeftForeArm")) || BoneStr.Contains(TEXT("LeftHand")))
		RootLimbBone = TEXT("LeftArm");
	else if (BoneStr.Contains(TEXT("RightShoulder")) || BoneStr.Contains(TEXT("RightArm")) || BoneStr.Contains(TEXT("RightForeArm")) || BoneStr.Contains(TEXT("RightHand")))
		RootLimbBone = TEXT("RightArm");
	else if (BoneStr.Contains(TEXT("LeftUpLeg")) || BoneStr.Contains(TEXT("LeftLeg")) || BoneStr.Contains(TEXT("LeftFoot")))
		RootLimbBone = TEXT("LeftUpLeg");
	else if (BoneStr.Contains(TEXT("RightUpLeg")) || BoneStr.Contains(TEXT("RightLeg")) || BoneStr.Contains(TEXT("RightFoot")))
		RootLimbBone = TEXT("RightUpLeg");
	else if (BoneStr.Contains(TEXT("Head")) || BoneStr.Contains(TEXT("Neck")))
		RootLimbBone = TEXT("Head");
	else
		return;

	if (MeshComp->IsBoneHiddenByName(RootLimbBone)) return;

	UGeometryCollection** FoundGC = FracturedLimbs.Find(RootLimbBone);
	if (!FoundGC || !(*FoundGC)) return;

	FVector BoneLoc = MeshComp->GetBoneLocation(RootLimbBone);
	FQuat CurrentBoneQuat = MeshComp->GetBoneQuaternion(RootLimbBone);
	FQuat RotOffset = LimbRotationOffsets.Contains(RootLimbBone) ? LimbRotationOffsets[RootLimbBone] : FQuat::Identity;

	FRotator ExactSpawnRot = (CurrentBoneQuat * RotOffset).Rotator();

	MeshComp->HideBoneByName(RootLimbBone, EPhysBodyOp::PBO_Term);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AGeometryCollectionActor* LimbActor = GetWorld()->SpawnActor<AGeometryCollectionActor>(
		AGeometryCollectionActor::StaticClass(),
		BoneLoc,
		ExactSpawnRot,
		SpawnParams
	);

	if (LimbActor && LimbActor->GetGeometryCollectionComponent())
	{
		UGeometryCollectionComponent* GCComp = LimbActor->GetGeometryCollectionComponent();
		GCComp->SetRestCollection(*FoundGC);

		GCComp->SetCollisionProfileName(TEXT("Custom"));
		GCComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GCComp->SetCollisionObjectType(ECC_Destructible);
		GCComp->SetCollisionResponseToAllChannels(ECR_Ignore);
		GCComp->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
		GCComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
		GCComp->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		GCComp->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);

		GCComp->SetSimulatePhysics(true);
		GCComp->RecreatePhysicsState();
		LimbActor->SetLifeSpan(6.0f);

		TWeakObjectPtr<UGeometryCollectionComponent> WeakGC = GCComp;
		GetWorld()->GetTimerManager().SetTimerForNextTick([WeakGC, BoneLoc]()
			{
				if (WeakGC.IsValid())
				{
					FVector CenterLoc = WeakGC->GetCenterOfMass();
					if (CenterLoc.Equals(BoneLoc, 1.0f))
					{
						CenterLoc = WeakGC->Bounds.Origin;
					}

					WeakGC->WakeAllRigidBodies();

					WeakGC->ApplyExternalStrain(0, CenterLoc, 250.0f, 3, 0.0f, 1000000.0f);

					WeakGC->AddRadialImpulse(
						CenterLoc,
						150.0f,
						250.0f,
						ERadialImpulseFalloff::RIF_Constant,
						true
					);
				}
			});
	}
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Shoot
void ABotCharacter::ShootWeapon()
{
	if (CurrentState == EBotState::Dead || !HasWeapon()) return;

	AAIController* AIC = Cast<AAIController>(GetController());
	if (!AIC || !AIC->GetBlackboardComponent()) return;

	AActor* TargetActor = Cast<AActor>(AIC->GetBlackboardComponent()->GetValueAsObject(TEXT("TargetActor")));
	if (!TargetActor) return;

	SetBotState(EBotState::Shooting);

	bUseControllerRotationYaw = false;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bUseControllerDesiredRotation = true;
		GetCharacterMovement()->bOrientRotationToMovement = false;
	}
	if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(CurrentWeapon))
	{
		Weapon->Fire(FVector::ZeroVector, FRotator::ZeroRotator, true);
		GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Green, FString::Printf(TEXT("Fire")));
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Attack
void ABotCharacter::MeleeAttackTarget(AActor* Target)
{
	SetBotState(EBotState::Attacking);

	if (MeshComp && RightHookMontage && LeftHookMontage)
	{
		UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
		if (AnimInstance)
		{
			GetCharacterMovement()->StopMovementImmediately();

			if (bIsRightHook)
			{
				AnimInstance->Montage_Play(RightHookMontage);
				bIsRightHook = false;
			}
			else
			{
				AnimInstance->Montage_Play(LeftHookMontage);
				bIsRightHook = true;
			}
		}
	}
	GetWorld()->GetTimerManager().SetTimer(PunchCheckTimerHandle, this, &ABotCharacter::CheckPlayerInSphere, PunchCheckDuration, false);

}
void ABotCharacter::CheckPlayerInSphere() 
{
	GEngine->AddOnScreenDebugMessage(-1, 1.0f, FColor::Green, FString::Printf(TEXT("CheckPlayerInSphere")));
	FVector SphereCenter = GetActorLocation() + (GetActorForwardVector() * 90.0f);
	float SphereRadius = 40.0f;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel1));

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	TArray<AActor*> OutActors;
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		SphereCenter,
		SphereRadius,
		ObjectTypes,
		nullptr,
		ActorsToIgnore,
		OutActors
	);


	for (AActor* HitActor : OutActors)
	{
		if (HitActor) 
		{
			if (IPlayerInterface* Player = Cast<IPlayerInterface>(HitActor)) 
			{
				Player->Death();
				break;
			}
		}
	}

	DrawDebugSphere(
		GetWorld(),
		SphereCenter,
		SphereRadius,
		16,
		FColor::Green,
		false,
		1.0f
	);
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Take Weapon
void ABotCharacter::SetupWeapon(AActor* WeaponActor)
{
	if (!WeaponActor || HasWeapon() || WeaponActor == this || WeaponActor == GetController()) return;

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (AnimInstance && PickUpPistolMontage)
	{
		WeaponActor->SetOwner(this);
		SetBotState(EBotState::PickingUpGun);
		AnimInstance->Montage_Play(PickUpPistolMontage);
	}
}

void ABotCharacter::EquipWeapon(AActor* WeaponActor)
{
	if (!WeaponActor || !MeshComp) return;

	WeaponActor->SetActorEnableCollision(false);
	if (UPrimitiveComponent* WeaponRoot = Cast<UPrimitiveComponent>(WeaponActor->GetRootComponent()))
	{
		WeaponRoot->SetSimulatePhysics(false);
	}

	FAttachmentTransformRules AttachmentRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepWorld,
		true
	);
	WeaponActor->AttachToComponent(MeshComp, AttachmentRules, TEXT("PistolSocket"));
	WeaponActor->SetOwner(this);

	ConfirmWeaponPickup(WeaponActor);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// GetDynamicAcceptableRadius

float ABotCharacter::GetDynamicAcceptableRadius(AActor* TargetActor)
{
	if (!TargetActor) return 100.0f;

	float BaseShootRadius = 700.0f;
	float BaseMeleeRadius = 50.0f;
	float WallCircumventRadius = 150.0f;

	if (!HasWeapon() || !TargetActor->IsA(APawn::StaticClass()))
	{
		return BaseMeleeRadius;
	}

	UWorld* World = GetWorld();
	if (World && MeshComp)
	{
		FName SocketName = TEXT("PistolSocket");

		FVector StartLocation = MeshComp->GetSocketLocation(SocketName);

		FVector EndLocation = TargetActor->GetActorLocation() + FVector(0, 0, 30.0f);

		FHitResult HitResult;
		FCollisionQueryParams TraceParams(FName(TEXT("WallCheckTrace")), true, this);
		TraceParams.AddIgnoredActor(TargetActor);

		if (CurrentWeapon)
		{
			TraceParams.AddIgnoredActor(CurrentWeapon);
		}

		bool bHitWall = World->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, TraceParams);

		if (bHitWall && HitResult.GetActor())
		{
			return WallCircumventRadius;
		}
	}

	return BaseShootRadius;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// CanSeeTargetFromWeapon
bool ABotCharacter::CanSeeTargetFromWeapon(AActor* Target, bool bRequireBoth, float DebugDuration) const
{
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!World || !MeshComp || !Capsule || !Target)
	{
		return false;
	}

	FVector SocketLoc = MeshComp->GetSocketLocation(TEXT("PistolSocket"));

	FVector HighTargetLocation = Target->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	FVector DirToTarget = (HighTargetLocation - SocketLoc).GetSafeNormal2D();
	FVector RightDir = FVector::CrossProduct(FVector::UpVector, DirToTarget).GetSafeNormal();

	float SideOffset = Capsule->GetScaledCapsuleRadius() * 0.75f;

	FVector LeftStart = SocketLoc - (RightDir * SideOffset);
	FVector RightStart = SocketLoc + (RightDir * SideOffset);

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = true;
	TraceParams.AddIgnoredActor(this);
	TraceParams.AddIgnoredActor(Target);
	if (CurrentWeapon)
	{
		TraceParams.AddIgnoredActor(CurrentWeapon);
	}

	FHitResult HitLeft, HitCenter, HitRight;

	bool bLeftBlocked = World->LineTraceSingleByChannel(HitLeft, LeftStart, HighTargetLocation, ECC_Visibility, TraceParams);
	bool bRightBlocked = World->LineTraceSingleByChannel(HitRight, RightStart, HighTargetLocation, ECC_Visibility, TraceParams);
	bool bCenterBlocked = World->LineTraceSingleByChannel(HitCenter, SocketLoc, HighTargetLocation, ECC_Visibility, TraceParams);

	DrawDebugLine(World, LeftStart, HighTargetLocation, bLeftBlocked ? FColor::Orange : FColor::Cyan, false, DebugDuration, 0, 1.0f);
	DrawDebugLine(World, RightStart, HighTargetLocation, bRightBlocked ? FColor::Orange : FColor::Cyan, false, DebugDuration, 0, 1.0f);
	DrawDebugLine(World, SocketLoc, HighTargetLocation, bCenterBlocked ? FColor::Red : FColor::Green, false, DebugDuration, 0, 1.5f);

	return !bLeftBlocked && !bRightBlocked && !bCenterBlocked;
}
void ABotCharacter::ConfirmWeaponPickup(AActor* Weapon)
{
	CurrentWeapon = Weapon;
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = false;
		MoveComp->bUseControllerDesiredRotation = true;
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Highlight Bot

void ABotCharacter::SetHighlight(bool bEnable)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, FString::Printf(TEXT("SetHighlight: %d"), bEnable));
	}

	if (!MeshComp || !HighlightOverlayMaterial) return;

	if (CurrentState == EBotState::Dead)
	{
		MeshComp->SetOverlayMaterial(nullptr);
		return;
	}

	MeshComp->SetOverlayMaterial(bEnable ? HighlightOverlayMaterial : nullptr);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Bot Role

UBehaviorTree* ABotCharacter::GetBehaviorTreeForRole() const
{
	if (UBehaviorTree* const* FoundBT = RoleBehaviorTrees.Find(BotRole))
	{
		return *FoundBT;
	}
	return nullptr;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// SattionaryShooter Post

FVector ABotCharacter::GetGuardPostLocation() const
{
	return PostTargetActor ? PostTargetActor->GetActorLocation() : SpawnPostLocation;
}

