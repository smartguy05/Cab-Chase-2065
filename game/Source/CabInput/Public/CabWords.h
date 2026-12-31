#pragma once

#include "Widgets/SCompoundWidget.h"

// Words with pictures of buttons between them, as CabPrompt::Fill makes them: <key id="Gamepad_FaceButton_Bottom">A</>.
// The pictures are drawn here, so there is no image to keep a licence for. docs/gameplay/screens.md, Prompts.
class CABINPUT_API SCabWords : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabWords) : _Size(17), _Wide(0) {}
		SLATE_ATTRIBUTE(FText, Text)
		SLATE_ARGUMENT(int32, Size)
		SLATE_ARGUMENT(float, Wide) // Breaks the line there. 0 for never, below 0 at the edge of what it is in
		SLATE_ARGUMENT(TOptional<FLinearColor>, Colour)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	static TSharedRef<SWidget> Picture(const FString& Id, const FString& Name, int32 Size);
};
