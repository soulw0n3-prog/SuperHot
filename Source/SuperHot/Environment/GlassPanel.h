// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SuperHot/Interfaces/ApplyDamageInterface.h"
#include "GlassPanel.generated.h"

class UStaticMeshComponent;
class UGeometryCollection;
class USoundBase;
class USoundAttenuation;
class UCameraShakeBase;

UCLASS()
class SUPERHOT_API AGlassPanel : public AActor, public IApplyDamageInterface
{
	GENERATED_BODY()

public:
	AGlassPanel();
	virtual AActor* GetCurrentWeapon() override { return nullptr; }

	virtual void ApplyDamage(FVector PunchImpulse, int Damage, FName HitBoneName = NAME_None) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") UStaticMeshComponent* GlassMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Glass") UGeometryCollection* BrokenGlassCollection;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Glass") TSubclassOf<UCameraShakeBase> GlassBreakCameraShake;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Glass") USoundBase* ShatterSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Glass") USoundAttenuation* GlassAttenuation;

private:
	bool bIsBroken = false;
};