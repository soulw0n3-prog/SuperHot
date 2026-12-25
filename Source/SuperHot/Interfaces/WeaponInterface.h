// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WeaponInterface.generated.h"


UINTERFACE(MinimalAPI)
class UWeaponInterface : public UInterface
{
	GENERATED_BODY()
};

class SUPERHOT_API IWeaponInterface
{
	GENERATED_BODY()

public:
	virtual void Fire(const FVector& CameraLoc, const FRotator& CameraRot, bool isBot) = 0;
	virtual int GetAmmo() = 0;
	virtual void PlayReadyToFireSound() = 0;
};
