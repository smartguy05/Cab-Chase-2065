#pragma once

#include "InputCoreTypes.h"

enum class ECabMenuKey : uint8 { None, Up, Down, Left, Right, Accept, Back };

// The menus' own keys. A layout never changes them, so nobody can lock themselves out.
inline ECabMenuKey CabMenuKey(const FKey& Key)
{
	static const TMap<FKey, ECabMenuKey> Keys = {
		{ EKeys::Up, ECabMenuKey::Up }, { EKeys::Gamepad_DPad_Up, ECabMenuKey::Up }, { EKeys::Gamepad_LeftStick_Up, ECabMenuKey::Up },
		{ EKeys::Down, ECabMenuKey::Down }, { EKeys::Gamepad_DPad_Down, ECabMenuKey::Down }, { EKeys::Gamepad_LeftStick_Down, ECabMenuKey::Down },
		{ EKeys::Left, ECabMenuKey::Left }, { EKeys::Gamepad_DPad_Left, ECabMenuKey::Left }, { EKeys::Gamepad_LeftStick_Left, ECabMenuKey::Left },
		{ EKeys::Right, ECabMenuKey::Right }, { EKeys::Gamepad_DPad_Right, ECabMenuKey::Right }, { EKeys::Gamepad_LeftStick_Right, ECabMenuKey::Right },
		{ EKeys::Enter, ECabMenuKey::Accept }, { EKeys::Gamepad_FaceButton_Bottom, ECabMenuKey::Accept },
		{ EKeys::Escape, ECabMenuKey::Back }, { EKeys::Gamepad_FaceButton_Right, ECabMenuKey::Back },
	};
	return Keys.FindRef(Key);
}
