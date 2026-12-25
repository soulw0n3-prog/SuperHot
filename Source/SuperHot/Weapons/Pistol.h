// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "SuperHot/Interfaces/InteractInterface.h"
#include "SuperHot/Interfaces/WeaponInterface.h"
#include "SuperHot/Interfaces/HighlightInterface.h"


#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pistol.generated.h"

class UStaticMeshComponent;
class UAnimMontage;
class USphereComponent;
class UNiagaraSystem;
class UGeometryCollection;
class USoundBase;

UCLASS()
class SUPERHOT_API APistol : public AActor, public IInteractInterface, public IWeaponInterface, public IHighlightInterface
{
	GENERATED_BODY()
	
public:	
	APistol();

	virtual void Interact(AActor* Interactor) override;
	virtual void Drop(FVector ThrowVelocity) override;
	virtual void Fire(const FVector& CameraLoc, const FRotator& CameraRot, bool isBot) override;

	FORCEINLINE bool GetFlyingState() const { return bIsFlyingState; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") UStaticMeshComponent* PistolMesh;

	virtual int GetAmmo() override { return Ammo; }
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	UGeometryCollection* BrokenPistolCollection;

	virtual void ShatterPistol(const FVector& ImpactPoint, const FVector& HitNormal, const FVector& ThrowDirection) override;
	virtual void PlayReadyToFireSound() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") USphereComponent* InteractionSphere;
	UPROPERTY(EditDefaultsOnly, Category = "Components") TSubclassOf<class ABullet> BulletClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animations") UAnimMontage* PickupMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animations") UAnimMontage* ThrowMontage;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animations") UAnimMontage* FireMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") UNiagaraSystem* MuzzleFlashEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundAttenuation* PistolAttenuation;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* FireSound;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* ThrowSound;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* NoAmmoSound;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* PickupSound;
	UPROPERTY(EditDefaultsOnly, Category = "Audio") USoundBase* ReadyToFireSound;

	UPROPERTY() USkeletalMeshComponent* WeaponHolder;
	UPROPERTY() UAnimInstance* AnimInstance;

	UFUNCTION() void OnPistolHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
private:
	bool bIsFlyingState;
	UPROPERTY() AActor* LastOwner;

	int Ammo;


	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Interact
protected:

	UPROPERTY(EditDefaultsOnly, Category = "Weapon") float PickupCooldownAfterDrop;

	float LastDropTime;

public:
	virtual bool CanBePickedUp() const override { return (GetWorld()->GetTimeSeconds() - LastDropTime) >= PickupCooldownAfterDrop; }

	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Highlight Pistol
public:
	virtual void SetHighlight(bool bEnable) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Effects") UMaterialInterface* HighlightOverlayMaterial;
};