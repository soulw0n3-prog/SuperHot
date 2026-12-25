// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ShootAtTarget.generated.h"

UCLASS()
class SUPERHOT_API UBTTask_ShootAtTarget : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_ShootAtTarget();

protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};