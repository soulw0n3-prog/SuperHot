// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ClearBlackboardKey.generated.h"

UCLASS()
class SUPERHOT_API UBTTask_ClearBlackboardKey : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_ClearBlackboardKey();

protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector KeyToClear;
};