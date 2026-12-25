#include "BTDecorator_HasWeapon.h"
#include "AIController.h"
#include "SuperHot/AIBots/BotCharacter.h"

UBTDecorator_HasWeapon::UBTDecorator_HasWeapon()
{
    NodeName = "Has Weapon (C++)";

    INIT_DECORATOR_NODE_NOTIFY_FLAGS();
}

bool UBTDecorator_HasWeapon::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController) return false;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());

    return Bot && Bot->HasWeapon();
}