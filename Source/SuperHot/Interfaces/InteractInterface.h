// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractInterface.generated.h"


UINTERFACE(MinimalAPI)
class UInteractInterface : public UInterface
{
	GENERATED_BODY()
};

class SUPERHOT_API IInteractInterface
{
	GENERATED_BODY()

public:
	virtual void Interact(AActor* Interactor) = 0;
	virtual void Drop(FVector ThrowVelocity) = 0;

	virtual void ShatterPistol(const FVector& ImpactPoint, const FVector& HitNormal, const FVector& ThrowDirection) = 0;

	virtual bool CanBePickedUp() const = 0;
};
