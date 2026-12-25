#include "SuperHotPlayerController.h"
#include "Blueprint/UserWidget.h"

void ASuperHotPlayerController::ShowIntroScreen()
{
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}

	if (IntroScreenWidgetClass)
	{
		if (!ActiveIntroWidget)
		{
			ActiveIntroWidget = CreateWidget<UUserWidget>(this, IntroScreenWidgetClass);
		}

		if (ActiveIntroWidget && !ActiveIntroWidget->IsInViewport())
		{
			ActiveIntroWidget->AddToViewport(999);
		}
	}
}

void ASuperHotPlayerController::HideIntroScreen()
{
	if (ActiveIntroWidget)
	{
		if (UFunction* FadeOutFunc = ActiveIntroWidget->FindFunction(TEXT("PlayFadeOutAndClose")))
		{
			ActiveIntroWidget->ProcessEvent(FadeOutFunc, nullptr);
		}
		else
		{
			ActiveIntroWidget->RemoveFromParent();
		}
		ActiveIntroWidget = nullptr;
	}

	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}
}