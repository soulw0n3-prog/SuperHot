// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTDecorator_HasWeapon.generated.h"

UCLASS()
class SUPERHOT_API UBTDecorator_HasWeapon : public UBTDecorator
{
    GENERATED_BODY()

public:
    UBTDecorator_HasWeapon();

protected:
    virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
};