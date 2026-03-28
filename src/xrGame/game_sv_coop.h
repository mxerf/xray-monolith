#pragma once

#include "game_sv_single.h"

class xrServer;

// Server-side cooperative game mode.
// Extends the singleplayer game (with ALife) to accept a second player.
// The host plays as the normal singleplayer actor (spawned by ALife/level.spawn).
// The guest connects over the network and receives a freshly-spawned actor entity.
class game_sv_Coop : public game_sv_Single
{
private:
	typedef game_sv_Single inherited;

	// Client ID of the host (the first client to connect)
	ClientID m_host_client_id;
	bool m_host_registered;

	// Server-entity ID of the guest actor (0xffff while no guest is connected)
	u16 m_guest_actor_id;

public:
	game_sv_Coop();
	virtual ~game_sv_Coop();

	virtual LPCSTR type_name() const { return "coop"; };
	virtual void Create(shared_str& options);
	virtual void Update();

	virtual void OnPlayerConnect(ClientID id_who);
	virtual void OnPlayerDisconnect(ClientID id_who, LPSTR Name, u16 GameID);

	IC bool IsHostClient(ClientID id) const { return m_host_registered && (id == m_host_client_id); }

private:
	// Spawn a fresh actor entity for the guest near the host actor
	void SpawnGuestActor(ClientID id_who);
};
