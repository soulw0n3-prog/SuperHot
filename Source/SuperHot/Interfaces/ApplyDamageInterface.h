// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ApplyDamageInterface.generated.h"


UINTERFACE(MinimalAPI)
class UApplyDamageInterface : public UInterface
{
	GENERATED_BODY()
};

class SUPERHOT_API IApplyDamageInterface
{
	GENERATED_BODY()

public:
	virtual void ApplyDamage(FVector PunchImpulse, int Damage, FName HitBoneName = NAME_None) = 0;
	virtual AActor* GetCurrentWeapon() = 0;
};
