#include "CabInputMapping.h"

#include "InputAction.h"
#include "InputMappingContext.h"

UInputMappingContext* CabInputMapping::Make(UObject* Outer, const FCabPlayerControls& Choices, TMap<FKey, UInputAction*>& OutActions)
{
	OutActions.Reset();
	TSet<FKey> Keys = { EKeys::Escape };
	for (ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard })
	{
		for (const TPair<FCabSlot, FCabButton>& Pair : Choices.For(Device).Buttons) { Keys.Add(Pair.Value.Key); }
	}
	// The mouse flies whatever has been given to looking around
	if (Choices.Keyboard.bMouseFlies)
	{
		Keys.Add(EKeys::MouseX);
		Keys.Add(EKeys::MouseY);
	}
	UInputMappingContext* Context = NewObject<UInputMappingContext>(Outer);
	for (const FKey& Key : Keys)
	{
		UInputAction* Action = NewObject<UInputAction>(Context);
		Action->ValueType = EInputActionValueType::Axis1D;
		Action->bTriggerWhenPaused = true; // Or nobody could leave a paused game
		Context->MapKey(Action, Key);
		OutActions.Add(Key, Action);
	}
	return Context;
}
