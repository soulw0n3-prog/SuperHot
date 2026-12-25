#include "SuperHot/Player/PlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SuperHot/Player/SuperHotPlayerController.h"

#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Blueprint/UserWidget.h"

#include "SuperHot/Interfaces/InteractInterface.h"
#include "SuperHot/Interfaces/WeaponInterface.h"
#include "SuperHot/Interfaces/ApplyDamageInterface.h"
#include "SuperHot/Interfaces/HighlightInterface.h"

#include "AudioDevice.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;


	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComp"));
	CameraComp->SetupAttachment(GetRootComponent());


	ArmSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ArmSkeletalMesh"));
	ArmSkeletalMesh->SetupAttachment(CameraComp);


	MinTimeScale = 0.005f;
	MaxTimeScale = 1.0f;


	TakeSpeedupDuration = 0.5f;
	DropSpeedupDuration = 0.2f;
	FireSpeedupDuration = 0.2f;
	ApplyDamageSpeedupDuration = 0.5f;


	ApplyDamageAnimationDuration = 0.2f;
	FireAnimationDuration = 0.55f;	


	bCanApplyDamage = true;
	bIsRightHook = true;
	bCanFire = true;


	CurrentWeapon = nullptr;
	RayLength = 250.0f;
	WalkSpeed = 400.0f;

	LastHighlightedActor = nullptr;


	bIsDead = false;


	RestartHoldStartTime = 0.0f;
	bRestartTriggered = false;
	RestartHoldDuration = 2.0f;

	MaxLensDistortion = 1.5f;
	BaseLensDistortion = 0.0f;

	RestartHoldWidget = nullptr;

	bReturnToMenuTriggered = false;
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	if (CrosshairWidgetClass)
	{
		CrosshairWidget = CreateWidget<UCrosshairWidget>(GetWorld(), CrosshairWidgetClass);
		if (CrosshairWidget)
		{
			CrosshairWidget->AddToViewport();
		}
	}

	InitPostProcessLensMaterial();

}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateTimeScale();
	UpdateCrosshairAndHighlight();

	//GEngine->AddOnScreenDebugMessage(-1, DeltaTime, FColor::Purple, FString::Printf(TEXT("%d"), CurrentWeapon));
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (InputMapping)
			{
				Subsystem->AddMappingContext(InputMapping, 0);
			}
		}
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::StopJumping);

		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayerCharacter::Interact);
		EnhancedInputComponent->BindAction(DropAction, ETriggerEvent::Started, this, &APlayerCharacter::OnDropPressed);
		EnhancedInputComponent->BindAction(ReturnToMenuAction, ETriggerEvent::Started, this, &APlayerCharacter::OnReturnMenuStarted);

		EnhancedInputComponent->BindAction(RestartAction, ETriggerEvent::Started, this, &APlayerCharacter::OnRestartStarted);
		EnhancedInputComponent->BindAction(RestartAction, ETriggerEvent::Triggered, this, &APlayerCharacter::OnRestartTriggered);
		EnhancedInputComponent->BindAction(RestartAction, ETriggerEvent::Completed, this, &APlayerCharacter::OnRestartReleased);
		EnhancedInputComponent->BindAction(RestartAction, ETriggerEvent::Canceled, this, &APlayerCharacter::OnRestartReleased);
	}
}

///////////////////////////////////////////////////////////////////////////////////
// Movement
void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();

	const FRotator ControlRot = GetControlRotation();

	FVector Forward = ControlRot.Vector();
	Forward.Z = 0.f;
	Forward = Forward.GetSafeNormal();

	FVector Right = Forward.Cross(FVector::UpVector).GetSafeNormal();

	const FVector Direction = (Forward * Input.Y) - (Right * Input.X);

	AddMovementInput(Direction);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	AddControllerPitchInput(LookAxisVector.Y);
	AddControllerYawInput(LookAxisVector.X);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Return to menu
void APlayerCharacter::OnReturnMenuStarted()
{

	if (bReturnToMenuTriggered) return;
	bReturnToMenuTriggered = true;

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	if (LoadingScreenWidgetClass)
	{
		if (UUserWidget* LoadingScreenInstance = CreateWidget<UUserWidget>(GetWorld(), LoadingScreenWidgetClass))
		{
			LoadingScreenInstance->AddToViewport(100);

			if (UFunction* AnimFunc = LoadingScreenInstance->FindFunction(TEXT("PlayFadeIn")))
			{
				LoadingScreenInstance->ProcessEvent(AnimFunc, nullptr);
			}
		}
	}
	if (LoadingScreenSound)
	{
		UGameplayStatics::PlaySound2D(this, LoadingScreenSound);
	}

	GetWorld()->GetTimerManager().SetTimer(FadeInFinishedTimerHandle, this, &APlayerCharacter::OnLeaveLoadingFadeInFinished, 0.8f, false);
}
void APlayerCharacter::OnLeaveLoadingFadeInFinished() 
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), MinTimeScale);

	if (TransitionHoldWidgetClass)
	{
		if (UUserWidget* TransitionScreenInstance = CreateWidget<UUserWidget>(GetWorld(), TransitionHoldWidgetClass))
		{
			TransitionScreenInstance->AddToViewport(101);

			if (UFunction* AnimFunc = TransitionScreenInstance->FindFunction(TEXT("PlayFadeIn")))
			{
				TransitionScreenInstance->ProcessEvent(AnimFunc, nullptr);
			}
		}
	}
	if (TransitionScreenSound)
	{
		UGameplayStatics::PlaySound2D(this, TransitionScreenSound);
	}

	GetWorld()->GetTimerManager().SetTimer(PreRestartDelayHandle, this, &APlayerCharacter::ReturnToMainMenu, 1.0f * MinTimeScale, false);

}
void APlayerCharacter::ReturnToMainMenu()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	UGameplayStatics::SetGamePaused(GetWorld(), false);
	UGameplayStatics::OpenLevel(this, FName("MainMenu"));
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Restart Level

void APlayerCharacter::InitPostProcessLensMaterial()
{
	if (!LensDistortionMaterial || !GetWorld()) return;

	AActor* FoundVolume = UGameplayStatics::GetActorOfClass(GetWorld(), APostProcessVolume::StaticClass());
	if (APostProcessVolume* PPVolume = Cast<APostProcessVolume>(FoundVolume))
	{
		LensDistortionMID = UMaterialInstanceDynamic::Create(LensDistortionMaterial, this);

		TArray<FWeightedBlendable>& Blendables = PPVolume->Settings.WeightedBlendables.Array;
		bool bReplaced = false;

		for (FWeightedBlendable& Blendable : Blendables)
		{
			if (Blendable.Object == LensDistortionMaterial)
			{
				Blendable.Object = LensDistortionMID;
				bReplaced = true;
				break;
			}
		}

		if (!bReplaced)
		{
			Blendables.Add(FWeightedBlendable(1.0f, LensDistortionMID));
		}

		SetLensDistortionValue(BaseLensDistortion);
	}
}

void APlayerCharacter::SetLensDistortionValue(float Value)
{
	if (LensDistortionMID)
	{
		LensDistortionMID->SetScalarParameterValue(LensDistortionParamName, Value);
	}
}

void APlayerCharacter::OnRestartStarted()
{
	RestartHoldStartTime = GetWorld()->GetRealTimeSeconds();
	bRestartTriggered = false;

	if (RestartHoldWidgetClass && !RestartHoldWidget)
	{
		RestartHoldWidget = CreateWidget<UUserWidget>(GetWorld(), RestartHoldWidgetClass);
		if (RestartHoldWidget)
		{
			RestartHoldWidget->AddToViewport(50);
		}
	}

}

void APlayerCharacter::OnRestartTriggered()
{
	if (bRestartTriggered) return;

	float HeldRealSeconds = GetWorld()->GetRealTimeSeconds() - RestartHoldStartTime;
	float Alpha = FMath::Clamp(HeldRealSeconds / RestartHoldDuration, 0.0f, 1.0f);

	float CurrentDistortion = FMath::InterpEaseIn(BaseLensDistortion, MaxLensDistortion, Alpha, 2.0f);
	SetLensDistortionValue(CurrentDistortion);

	if (Alpha >= 1.0f)
	{
		bRestartTriggered = true;

		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

		if (LoadingScreenWidgetClass)
		{
			if (UUserWidget* LoadingScreenInstance = CreateWidget<UUserWidget>(GetWorld(), LoadingScreenWidgetClass))
			{
				LoadingScreenInstance->AddToViewport(100);

				if (UFunction* AnimFunc = LoadingScreenInstance->FindFunction(TEXT("PlayFadeIn")))
				{
					LoadingScreenInstance->ProcessEvent(AnimFunc, nullptr);
				}
			}
		}

		if (LoadingScreenSound)
		{
			UGameplayStatics::PlaySound2D(this, LoadingScreenSound);
		}

		SetLensDistortionValue(BaseLensDistortion);

		GetWorld()->GetTimerManager().SetTimer(FadeInFinishedTimerHandle, this, &APlayerCharacter::OnRestartLoadingFadeInFinished, 0.4f, false);
	}
}

void APlayerCharacter::OnRestartReleased()
{
	if (bRestartTriggered) return;

	SetLensDistortionValue(BaseLensDistortion);

	if (RestartHoldWidget)
	{
		RestartHoldWidget->RemoveFromParent();
		RestartHoldWidget = nullptr;
	}
}

void APlayerCharacter::RestartLevel()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	FName CurrentLevelName = FName(*UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
	UGameplayStatics::OpenLevel(this, CurrentLevelName);
}



///////////////////////////////////////////////////////////////////////////////////
// TimeScale
void APlayerCharacter::SpeedupTime(float SetInteractSpeedupDuration)
{
	LastInteractTime = GetWorld()->GetRealTimeSeconds();
	InteractSpeedupDuration = SetInteractSpeedupDuration;
}
void APlayerCharacter::UpdateTimeScale()
{
	if (bIsIntroSequenceActive || bReturnToMenuTriggered || bRestartTriggered || bIsDead || bIsLevelCompleted)
	{
		if (bIsLevelCompleted)
		{
			if (FAudioDeviceHandle AudioDevice = GetWorld()->GetAudioDevice())
			{
				AudioDevice->SetGlobalPitchModulation(1.0f, 0.0f);
			}
		}
		return;
	}

	if (GetCharacterMovement())
	{
		float TargetTimeScale = MinTimeScale;

		float TimeSinceLastInteract = GetWorld()->GetRealTimeSeconds() - LastInteractTime;

		if (GetCharacterMovement()->IsFalling())
		{
			TargetTimeScale = MaxTimeScale;
		}
		else
		{
			float CurrentSpeed = GetVelocity().Size();
			float SpeedAlpha = FMath::Clamp(CurrentSpeed / WalkSpeed, 0.0f, 1.0f);

			if (GetController())
			{
				FRotator CurrentControlRotation = GetController()->GetControlRotation();
				static FRotator LastControlRotation = CurrentControlRotation;
				FRotator DeltaRotation = (CurrentControlRotation - LastControlRotation).GetNormalized();
				LastControlRotation = CurrentControlRotation;

				float LookSpeed = (FMath::Abs(DeltaRotation.Yaw) + FMath::Abs(DeltaRotation.Pitch)) / 0.016f;
				float MaxLookSpeedThreshold = 720.0f;
				float MouseAlpha = FMath::Clamp(LookSpeed / MaxLookSpeedThreshold, 0.0f, 1.0f);
				float MouseBonus = MouseAlpha * 0.2f;

				float TotalAlpha = FMath::Clamp(SpeedAlpha + MouseBonus, 0.0f, 1.0f);

				TargetTimeScale = FMath::Lerp(MinTimeScale, MaxTimeScale, TotalAlpha);
			}
		}

		if (TimeSinceLastInteract < InteractSpeedupDuration)
		{
			TargetTimeScale = MaxTimeScale;
		}

		float CurrentTimeScale = UGameplayStatics::GetGlobalTimeDilation(GetWorld());


		float ActiveInterpSpeed = (TargetTimeScale < CurrentTimeScale) ? 50.0f : 10.0f;

		float NewTimeScale = FMath::FInterpTo(CurrentTimeScale, TargetTimeScale, 0.016f, ActiveInterpSpeed);

		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), NewTimeScale);

		if (FAudioDeviceHandle AudioDevice = GetWorld()->GetAudioDevice())
		{
			AudioDevice->SetGlobalPitchModulation(NewTimeScale, 0.0f);
		}

		if (NewTimeScale > 0.001f)
		{
			float TimeMultiplier = 1.0f / NewTimeScale;

			GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * TimeMultiplier;

			GetCharacterMovement()->MaxAcceleration = 2048.0f * TimeMultiplier;
		}

		CustomTimeDilation = 1.0f;
	}
}
///////////////////////////////////////////////////////////////////////////////////
// Interact
void APlayerCharacter::Interact()
{
	if (CurrentWeapon)
	{
		if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(CurrentWeapon))
		{
			if (bCanFire)
			{

				if (Weapon->GetAmmo() == -1)
				{
					OnDropPressed();
				}
				else
				{
					SpeedupTime(FireSpeedupDuration);

					bCanFire = false;

					FVector CameraLoc = CameraComp->GetComponentLocation();
					FRotator CameraRot = CameraComp->GetComponentRotation();
					Weapon->Fire(CameraLoc, CameraRot, false);

					GetWorld()->GetTimerManager().SetTimer(FireCooldownTimerHandle, this, &APlayerCharacter::ResetFireCooldown, FireAnimationDuration, false);
				}

			}

		}
		return;
	}

	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(this);

	FHitResult HitResult;
	StartBeam = CameraComp->GetComponentLocation();
	EndBeam = StartBeam + CameraComp->GetComponentRotation().Vector() * RayLength;

	if (GetWorld()->LineTraceSingleByChannel(HitResult, StartBeam, EndBeam, ECC_Visibility, TraceParams))
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor)
		{
			UPrimitiveComponent* HitComponent = HitResult.GetComponent();
			if (HitComponent) 
			{
				GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Orange, FString::Printf(TEXT("%s"), *HitActor->GetName()));
				GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Orange, FString::Printf(TEXT("%s"), *HitComponent->GetName()));

				if (IInteractInterface* Interactable = Cast<IInteractInterface>(HitActor))
				{
					if (!HitActor->GetOwner() && Interactable->CanBePickedUp())
					{
						SpeedupTime(TakeSpeedupDuration);

						Interactable->Interact(this);

						if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(HitActor))
						{
							CurrentWeapon = HitActor;
							CurrentWeapon->SetOwner(this);
						}
					}
				}
				if (IApplyDamageInterface* ApplyDamageable = Cast<IApplyDamageInterface>(HitActor))
				{
					if (bCanApplyDamage) 
					{
						bCanApplyDamage = false;

						SpeedupTime(ApplyDamageSpeedupDuration);
						PlayCameraShake(PunchCameraShake, 1.0f);

						FVector PunchDirection = CameraComp->GetForwardVector();
						ApplyDamageable->ApplyDamage(PunchDirection, 1, HitResult.BoneName);

						AnimInstance = ArmSkeletalMesh->GetAnimInstance();
						if (AnimInstance && LeftHookMontage && RightHookMontage)
						{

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
						GetWorld()->GetTimerManager().SetTimer(ApplyDamageCooldownTimerHandle, this, &APlayerCharacter::ResetApplyDamageCooldown, ApplyDamageAnimationDuration, false);
					}
				}
			}
		}
	}
	DrawDebugLine(GetWorld(), StartBeam, EndBeam, FColor::Green, false, 3.0f, 0, 2.0f);
}
void APlayerCharacter::ResetApplyDamageCooldown()
{
	bCanApplyDamage = true;
}
void APlayerCharacter::ResetFireCooldown()
{
	bCanFire = true;
	if (CurrentWeapon)
	{
		if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(CurrentWeapon))
		{
			Weapon->PlayReadyToFireSound();
		}
	}
}
void APlayerCharacter::OnDropPressed()
{
	if (CurrentWeapon) 
	{
		if (IInteractInterface* Interactable = Cast<IInteractInterface>(CurrentWeapon))
		{
			SpeedupTime(DropSpeedupDuration);
			PlayCameraShake(ThrowCameraShake, 0.8f);

			FVector ThrowDirection = CameraComp->GetForwardVector() * 4000.0f;
			Interactable->Drop(ThrowDirection);
			CurrentWeapon = nullptr;
		}
	}

}

///////////////////////////////////////////////////////////////////////////////////
// Spawn With Weapon

void APlayerCharacter::EquipStartingWeapon(TSubclassOf<AActor> WeaponClass)
{
	if (!WeaponClass || CurrentWeapon) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* SpawnedWeapon = GetWorld()->SpawnActor<AActor>(WeaponClass, GetActorLocation(), GetActorRotation(), SpawnParams);
	if (SpawnedWeapon)
	{
		if (IInteractInterface* Interactable = Cast<IInteractInterface>(SpawnedWeapon))
		{
			Interactable->Interact(this);
		}
		CurrentWeapon = SpawnedWeapon;
		CurrentWeapon->SetOwner(this);
	}
}
///////////////////////////////////////////////////////////////////////////////////
// Death
void APlayerCharacter::Death()
{
	if (bIsDead || bIsIntroSequenceActive) return;
	bIsDead = true;

	if (CrosshairWidget)
	{
		CrosshairWidget->RemoveFromParent();
	}
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}

	if (ArmSkeletalMesh)
	{
		ArmSkeletalMesh->SetVisibility(false, true);
	}

	float FallTimeDilation = 0.4f;
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), FallTimeDilation);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	PlayCameraShake(DeathCameraShake, 1.0f);

	if (DeathSound)
	{
		UGameplayStatics::PlaySound2D(this, DeathSound);
	}

	GetWorld()->GetTimerManager().SetTimer(
		DeathFallTimerHandle,
		this,
		&APlayerCharacter::StartDeathLoadingScreen,
		DeathAnimDuration * FallTimeDilation,
		false
	);
}

void APlayerCharacter::StartDeathLoadingScreen()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	if (LoadingScreenWidgetClass)
	{
		if (UUserWidget* LoadingScreenInstance = CreateWidget<UUserWidget>(GetWorld(), LoadingScreenWidgetClass))
		{
			LoadingScreenInstance->AddToViewport(100);

			if (UFunction* FadeInFunc = LoadingScreenInstance->FindFunction(TEXT("PlayFadeIn")))
			{
				LoadingScreenInstance->ProcessEvent(FadeInFunc, nullptr);
			}
		}
	}

	if (LoadingScreenSound)
	{
		UGameplayStatics::PlaySound2D(this, LoadingScreenSound);
	}

	GetWorld()->GetTimerManager().SetTimer(FadeInFinishedTimerHandle, this, &APlayerCharacter::OnRestartLoadingFadeInFinished, 0.4f, false);
}


///////////////////////////////////////////////////////////////////////////////////
// SetCrosshair

void APlayerCharacter::UpdateCrosshairAndHighlight()
{
	if (!CrosshairWidget || !CameraComp) return;

	ECrosshairState DesiredState = ECrosshairState::Default;
	AActor* NewHighlightedActor = nullptr;

	if (CurrentWeapon)
	{
		bool bHasAmmo = true;
		if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(CurrentWeapon))
		{
			bHasAmmo = (Weapon->GetAmmo() >= 0);
		}
		DesiredState = (!bCanFire && bHasAmmo) ? ECrosshairState::WeaponCooldown : ECrosshairState::WeaponReady;
	}
	else
	{
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(this);

		FHitResult HitResult;
		FVector TraceStart = CameraComp->GetComponentLocation();
		FVector TraceEnd = TraceStart + CameraComp->GetComponentRotation().Vector() * RayLength;

		if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, TraceParams))
		{
			AActor* HitActor = HitResult.GetActor();
			UPrimitiveComponent* HitComponent = HitResult.GetComponent();

			if (HitActor && HitComponent)
			{
				if (!HitActor->GetOwner())
				{
					if (IInteractInterface* Interactable = Cast<IInteractInterface>(HitActor))
					{
						if (Interactable->CanBePickedUp())
						{
							DesiredState = ECrosshairState::Interact;
							NewHighlightedActor = HitActor;
						}
					}
				}
				if (IApplyDamageInterface* Attackable = Cast<IApplyDamageInterface>(HitActor))
				{
					DesiredState = ECrosshairState::Punch;
					NewHighlightedActor = HitActor;
				}
			}
		}
	}

	if (NewHighlightedActor != LastHighlightedActor)
	{
		if (LastHighlightedActor)
		{
			if (IHighlightInterface* OldHighlight = Cast<IHighlightInterface>(LastHighlightedActor))
			{
				OldHighlight->SetHighlight(false);
			}
		}

		LastHighlightedActor = NewHighlightedActor;

		if (LastHighlightedActor)
		{
			if (IHighlightInterface* NewHighlight = Cast<IHighlightInterface>(LastHighlightedActor))
			{
				NewHighlight->SetHighlight(true);
			}
		}
	}

	if (DesiredState != CurrentCrosshairState)
	{
		CurrentCrosshairState = DesiredState;
		CrosshairWidget->OnCrosshairStateChanged(CurrentCrosshairState);
	}
}

///////////////////////////////////////////////////////////////////////////////////
// CameraShake

void APlayerCharacter::PlayCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale)
{
	if (!ShakeClass) return;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraShake(ShakeClass, Scale);
		}
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// Intro
void APlayerCharacter::StartIntroShotSequence(float IntroScreenDuration, float IntroTimeDilation)
{
	if (bIsIntroSequenceActive || IntroScreenDuration <= 0.0f) return;

	ASuperHotPlayerController* SHController = Cast<ASuperHotPlayerController>(GetController());
	if (!SHController) return;

	bIsIntroSequenceActive = true;
	LastInteractTime = -10.0f;

	SHController->ShowIntroScreen();

	if (CurrentWeapon)
	{
		if (IWeaponInterface* Weapon = Cast<IWeaponInterface>(CurrentWeapon))
		{
			if (bCanFire)
			{
				bCanFire = false;
				FVector CameraLoc = CameraComp->GetComponentLocation();
				FRotator CameraRot = CameraComp->GetComponentRotation();
				Weapon->Fire(CameraLoc, CameraRot, false);

				GetWorld()->GetTimerManager().SetTimer(FireCooldownTimerHandle, this, &APlayerCharacter::ResetFireCooldown, FireAnimationDuration, false);
			}
		}
	}

	float ClampedTimeDilation = FMath::Max(0.001f, IntroTimeDilation);
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), ClampedTimeDilation);

	float TimerDelay = IntroScreenDuration * ClampedTimeDilation;
	GetWorld()->GetTimerManager().SetTimer(IntroSequenceTimerHandle, this, &APlayerCharacter::FinishIntroShotSequence, TimerDelay, false);
}

void APlayerCharacter::FinishIntroShotSequence()
{
	bIsIntroSequenceActive = false;

	LastInteractTime = -10.0f;
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), MinTimeScale);

	if (ASuperHotPlayerController* SHController = Cast<ASuperHotPlayerController>(GetController()))
	{
		SHController->HideIntroScreen();
	}
}

void APlayerCharacter::OnRestartLoadingFadeInFinished()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), MinTimeScale);
	GetWorld()->GetTimerManager().SetTimer(PreRestartDelayHandle, this, &APlayerCharacter::RestartLevel, 1.0f * MinTimeScale, false);
}