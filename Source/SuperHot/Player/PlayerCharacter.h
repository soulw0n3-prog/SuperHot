// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "SuperHot/Interfaces/PlayerInterface.h"

#include "SuperHot/UI/CrosshairWidget.h"

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PlayerCharacter.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
class UUserWidget;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USoundBase;

UCLASS()
class SUPERHOT_API APlayerCharacter : public ACharacter, public IPlayerInterface
{
	GENERATED_BODY()

public:
	APlayerCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
protected:
	virtual void BeginPlay() override;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Components
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite) UCameraComponent* CameraComp;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) USkeletalMeshComponent* ArmSkeletalMesh;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Movement
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Input) UInputMappingContext* InputMapping;
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* MoveAction;
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* LookAction;
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* JumpAction;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

private:
	float WalkSpeed;


	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Restart Level
protected:

	UPROPERTY(EditDefaultsOnly, Category = "Restart")
	TSubclassOf<class UUserWidget> RestartHoldWidgetClass;

	UPROPERTY()
	class UUserWidget* RestartHoldWidget;

	UPROPERTY(EditAnywhere, Category = Input)
	UInputAction* RestartAction;

	UPROPERTY(EditDefaultsOnly, Category = "PostProcess")
	UMaterialInterface* LensDistortionMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "PostProcess")
	FName LensDistortionParamName = TEXT("Lens Distortion");

	UPROPERTY(EditDefaultsOnly, Category = "PostProcess")
	float BaseLensDistortion;

	UPROPERTY(EditDefaultsOnly, Category = "PostProcess")
	float MaxLensDistortion;

	void OnRestartStarted();
	void OnRestartTriggered();
	void OnRestartReleased();

private:
	UPROPERTY()
	UMaterialInstanceDynamic* LensDistortionMID = nullptr;

	float RestartHoldStartTime;
	bool bRestartTriggered;
	float RestartHoldDuration;
	FTimerHandle PreRestartDelayHandle;

	void InitPostProcessLensMaterial();
	void SetLensDistortionValue(float Value);

	void RestartLevel();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Return to menu
protected:
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* ReturnToMenuAction;

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ReturnToMainMenu();

	UPROPERTY(EditDefaultsOnly, Category = "Menu") TSubclassOf<class UUserWidget> TransitionHoldWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* TransitionScreenSound;

private:
	void OnReturnMenuStarted();
	void OnLeaveLoadingFadeInFinished();

	bool bReturnToMenuTriggered;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// TimeScale

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Superhot Time") float MinTimeScale;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Superhot Time") float MaxTimeScale;

private:
	void UpdateTimeScale();


protected:
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Interact
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* InteractAction;

	FVector StartBeam;
	FVector EndBeam;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction") float RayLength;

	UPROPERTY() UAnimInstance* AnimInstance;

public:
	UFUNCTION(BlueprintCallable, Category = "Interaction") void Interact();


	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Spawn With Weapon
public:
	UFUNCTION(BlueprintCallable, Category = "Starting Equipment") void EquipStartingWeapon(TSubclassOf<AActor> WeaponClass);

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Drop
public:
	UPROPERTY(EditAnywhere, Category = Input) UInputAction* DropAction;

	void OnDropPressed();

private:
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Punch
	FTimerHandle ApplyDamageCooldownTimerHandle;
	void ResetApplyDamageCooldown();
	float ApplyDamageAnimationDuration;
	bool bCanApplyDamage;
	bool bIsRightHook;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animations") UAnimMontage* LeftHookMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animations") UAnimMontage* RightHookMontage;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Fire
protected:
	UPROPERTY(BlueprintReadOnly, Category = "Combat") AActor* CurrentWeapon;

	FTimerHandle FireCooldownTimerHandle;
	void ResetFireCooldown();
	float FireAnimationDuration;
	bool bCanFire;

private:
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// SpeedUp
	void SpeedupTime(float SetInteractSpeedupDuration);
	float LastInteractTime;
	float InteractSpeedupDuration;

	float TakeSpeedupDuration;
	float DropSpeedupDuration;
	float FireSpeedupDuration;
	float ApplyDamageSpeedupDuration;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Death
private:
	virtual void Death() override;

	bool bIsDead;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<UUserWidget> LoadingScreenWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* LoadingScreenSound;

	UPROPERTY(EditDefaultsOnly, Category = "Animation") TSubclassOf<UCameraShakeBase> DeathCameraShake;
	UPROPERTY(EditDefaultsOnly, Category = "Animation") float DeathAnimDuration = 0.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* DeathSound;

private:
	FTimerHandle DeathFallTimerHandle;

	void StartDeathLoadingScreen();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Intro
public:
	UFUNCTION(BlueprintCallable, Category = "Intro Scene")
	void StartIntroShotSequence(float IntroScreenDuration = 0.8f, float BulletFlightGameTime = 0.25f);

private:
	bool bIsIntroSequenceActive = false;
	FTimerHandle IntroSequenceTimerHandle;

	FTimerHandle FadeInFinishedTimerHandle;
	void OnRestartLoadingFadeInFinished();

	void FinishIntroShotSequence();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Crosshair Widget & Highlight

protected:
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<UCrosshairWidget> CrosshairWidgetClass;

	UPROPERTY() UCrosshairWidget* CrosshairWidget;

	ECrosshairState CurrentCrosshairState = ECrosshairState::Default;

	void UpdateCrosshairAndHighlight();

private:
	UPROPERTY() AActor* LastHighlightedActor;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// CameraShake

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake") TSubclassOf<UCameraShakeBase> PunchCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake") TSubclassOf<UCameraShakeBase> ThrowCameraShake;

	void PlayCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale = 1.0f);

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// LevelCompleted
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Superhot Time") bool bIsLevelCompleted = false;
};