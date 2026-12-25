#include "BTTask_MoveToTarget.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "AITypes.h"
#include "SuperHot/AIBots/BotCharacter.h"
#include "DrawDebugHelpers.h"

UBTTask_MoveToTarget::UBTTask_MoveToTarget()
{
    NodeName = "Move To Target (Custom)";
    BlackboardKey.SelectedKeyName = TEXT("TargetActor");

    bNotifyTick = true;

    ShootDistance = 600.0f;
    MeleeDistance = 100.0f;
}

EBTNodeResult::Type UBTTask_MoveToTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

    if (!AIController || !Blackboard) return EBTNodeResult::Failed;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
    if (!Bot) return EBTNodeResult::Failed;

    if (Bot->GetBotRole() == EBotRole::StationaryShooter && Bot->HasWeapon())
    {
        FVector GuardLoc = Blackboard->GetValueAsVector(TEXT("GuardLocation"));
        if (!FAISystem::IsValidLocation(GuardLoc)) return EBTNodeResult::Failed;

        Bot->SetBotState(EBotState::Moving);

        EPathFollowingRequestResult::Type MoveResult = AIController->MoveToLocation(
            GuardLoc, 50.0f, true, true, false, true, nullptr, true
        );

        if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
        {
            return EBTNodeResult::InProgress;
        }

        if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
        {
            Bot->SetBotState(EBotState::Idle);
            return EBTNodeResult::Succeeded;
        }

        return EBTNodeResult::Failed;
    }

    AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(BlackboardKey.SelectedKeyName));

    if (Target)
    {
        Bot->SetBotState(EBotState::Moving);

        float DynamicRadius = Bot->GetDynamicAcceptableRadius(Target);

        EPathFollowingRequestResult::Type MoveResult = AIController->MoveToActor(
            Target, DynamicRadius, true, true, true, nullptr, true
        );

        if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
        {
            return EBTNodeResult::InProgress;
        }

        if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
        {
            if (Bot->HasWeapon() && !Bot->CanSeeTargetFromWeapon(Target, true, 2.0f))
            {
                AIController->MoveToActor(Target, 60.0f, true, true, true, nullptr, true);
                return EBTNodeResult::InProgress;
            }

            if (!Bot->HasWeapon() && BlackboardKey.SelectedKeyName == TEXT("TargetActor"))
            {
                return EBTNodeResult::InProgress;
            }

            Bot->SetBotState(EBotState::Idle);
            return EBTNodeResult::Succeeded;
        }
    }

    return EBTNodeResult::Failed;
}

void UBTTask_MoveToTarget::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

    AAIController* AIController = OwnerComp.GetAIOwner();
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

    if (!AIController || !AIController->GetPathFollowingComponent() || !Blackboard) return;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
    if (!Bot)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    EPathFollowingStatus::Type MoveStatus = AIController->GetPathFollowingComponent()->GetStatus();

    if (Bot->GetBotRole() == EBotRole::StationaryShooter && Bot->HasWeapon())
    {
        if (MoveStatus == EPathFollowingStatus::Idle)
        {
            Bot->SetBotState(EBotState::Idle);
            FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
        }
        return;
    }

    AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(BlackboardKey.SelectedKeyName));
    if (!Target)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    float DistanceToTarget = FVector::Dist(Bot->GetActorLocation(), Target->GetActorLocation());

    bool bGunsightClear = Bot->CanSeeTargetFromWeapon(Target, true, -1.0f);

    if (Bot->HasWeapon() && bGunsightClear && DistanceToTarget <= ShootDistance)
    {
        AIController->StopMovement();
        Bot->SetBotState(EBotState::Idle);
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
        return;
    }

    float TargetRadius = (!Bot->HasWeapon() || !bGunsightClear) ? MeleeDistance : ShootDistance;
    AIController->GetPathFollowingComponent()->SetAcceptanceRadius(TargetRadius);

    if (MoveStatus == EPathFollowingStatus::Idle)
    {
        if (!Bot->HasWeapon() && BlackboardKey.SelectedKeyName == TEXT("TargetActor"))
        {
            FVector DirectionToTarget = Target->GetActorLocation() - Bot->GetActorLocation();
            DirectionToTarget.Z = 0.0f;

            if (!DirectionToTarget.IsNearlyZero())
            {
                FRotator DesiredRot = DirectionToTarget.Rotation();
                FRotator CurrentRot = Bot->GetActorRotation();

                FRotator NewRot = FMath::RInterpTo(CurrentRot, DesiredRot, DeltaSeconds, 15.0f);
                Bot->SetActorRotation(NewRot);

                float AngleDiff = FMath::Abs(FMath::FindDeltaAngleDegrees(NewRot.Yaw, DesiredRot.Yaw));

                if (AngleDiff > 10.0f)
                {
                    return;
                }
            }
        }

        Bot->SetBotState(EBotState::Idle);
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
    }
}

void UBTTask_MoveToTarget::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (AIController)
    {
        if (ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn()))
        {
            if (Bot->GetCurrentState() == EBotState::Moving)
            {
                Bot->SetBotState(EBotState::Idle);
            }
        }
    }

    UBTTaskNode::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}
