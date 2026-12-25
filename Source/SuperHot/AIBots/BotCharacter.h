// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "SuperHot/Interfaces/ApplyDamageInterface.h"
#include "SuperHot/Interfaces/HighlightInterface.h"

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BotCharacter.generated.h"

class UNiagaraSystem;
class UAnimMontage;
class USoundBase;
class USphereComponent;
class UGeometryCollection;
class UBehaviorTree;

UENUM(BlueprintType)
enum class EBotRole : uint8
{
	Universal			UMETA(DisplayName = "Universal (All Actions)"),
	MeleeOnly			UMETA(DisplayName = "Melee Only (Ignore Guns)"),
	StationaryShooter	UMETA(DisplayName = "Stationary Shooter")
};

UENUM(BlueprintType)
enum class EBotState : uint8
{
	Idle,
	Moving,
	Attacking,
	Stunned,
	PickingUpGun,
	Shooting,
	Dead
};

UCLASS()
class SUPERHOT_API ABotCharacter : public ACharacter, public IApplyDamageInterface, public IHighlightInterface
{
	GENERATED_BODY()

public:
	ABotCharacter();
	virtual void Tick(float DeltaTime) override;
protected:
	virtual void PossessedBy(AController* NewController) override;
	virtual void BeginPlay() override;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Apply Damage
	virtual void ApplyDamage(FVector PunchImpulse, int Damage, FName HitBoneName) override;	
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Bot Components
private:
	USkeletalMeshComponent* MeshComp;
public:
	UPROPERTY(BlueprintReadOnly, Category = "AI|Aiming") float AimPitchAngle;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Animations
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animations") UAnimMontage* HitReactionMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animations") UAnimMontage* RightHookMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animations") UAnimMontage* LeftHookMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animations") UAnimMontage* TakePistolMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animations") UAnimMontage* PickUpPistolMontage;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Particles
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") UNiagaraSystem* HitShardsEffect;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Sound
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundAttenuation* BotAttenuation;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* HitSound;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* DieSound;

private:
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Defaults

	float WalkSpeed;
	int Health;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// State
private:
	EBotState CurrentState;

public:
	float LastHitTime;

	void SetBotState(EBotState NewState);
	FORCEINLINE EBotState GetCurrentState() const { return CurrentState; }

public:
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Weapon

	void ConfirmWeaponPickup(AActor* Weapon);
	void EquipWeapon(AActor* WeaponActor);

	FORCEINLINE bool HasWeapon() const { return CurrentWeapon != nullptr; }
	virtual AActor* GetCurrentWeapon() override { return CurrentWeapon; }

	void SetupWeapon(AActor* WeaponActor);
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Role", meta = (ExposeOnSpawn = "true")) bool bSpawnWithWeapon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Role") TSubclassOf<AActor> StartingWeaponClass;

public:
	void ShootWeapon();
	void MeleeAttackTarget(AActor* Target);

	bool CanSeeTargetFromWeapon(AActor* Target, bool bRequireBoth = false, float DebugDuration = -1.0f) const;
	float GetDynamicAcceptableRadius(AActor* TargetActor);

private:
	UPROPERTY() AActor* CurrentWeapon;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// SattionaryShooter Post
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Role", meta = (ExposeOnSpawn = "true")) AActor* PostTargetActor = nullptr;

	FVector GetGuardPostLocation() const;

private:
	FVector SpawnPostLocation;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Attack
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat") USphereComponent* AttackZoneSphere;

	UPROPERTY(EditAnywhere) float PunchCheckDuration;

private:
	FTimerHandle PunchCheckTimerHandle;

	UFUNCTION() void CheckPlayerInSphere();

	bool bIsRightHook;


	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Shatter Bot
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Destruction") TMap<FName, UGeometryCollection*> FracturedLimbs;

private:
	void ShatterBone(FName HitBoneName, FVector PunchImpulse);
	TMap<FName, FQuat> LimbRotationOffsets;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Highlight Bot
public:
	virtual void SetHighlight(bool bEnable) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Effects") UMaterialInterface* HighlightOverlayMaterial;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Bot Role
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Role") EBotRole BotRole = EBotRole::Universal;
	FORCEINLINE EBotRole GetBotRole() const { return BotRole; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Role") TMap<EBotRole, UBehaviorTree*> RoleBehaviorTrees;

	UFUNCTION(BlueprintPure, Category = "AI|Role") UBehaviorTree* GetBehaviorTreeForRole() const;

};