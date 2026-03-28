#pragma once

#include "game_cl_single.h"

// Client-side cooperative game mode.
// On the host machine this behaves identically to single-player (same UI, same ALife).
// On the guest machine, the UI is also SP-style but with some features
// disabled (quest management, save/load, etc.) in later phases.
class game_cl_Coop : public game_cl_Single
{
	typedef game_cl_Single inherited;

public:
	game_cl_Coop();

	virtual CUIGameCustom* createGameUI();
	virtual bool IsServerControlHits() { return true; };
};
