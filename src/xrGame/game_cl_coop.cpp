#include "pch_script.h"
#include "game_cl_coop.h"
#include "UIGameSP.h"
#include "clsid_game.h"

game_cl_Coop::game_cl_Coop()
{
}

CUIGameCustom* game_cl_Coop::createGameUI()
{
	// Reuse the singleplayer UI — it already handles everything we need
	CLASS_ID clsid = CLSID_GAME_UI_SINGLE;
	CUIGameSP* pUIGame = smart_cast<CUIGameSP*>(NEW_INSTANCE(clsid));
	R_ASSERT(pUIGame);
	pUIGame->Load();
	pUIGame->SetClGame(this);
	pUIGame->Init(0);
	pUIGame->Init(1);
	pUIGame->Init(2);
	return pUIGame;
}
