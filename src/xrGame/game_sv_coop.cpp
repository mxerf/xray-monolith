#include "stdafx.h"
#include "game_sv_coop.h"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "alife_simulator.h"
#include "alife_object_registry.h"
#include "alife_graph_registry.h"
#include "Level.h"

game_sv_Coop::game_sv_Coop()
{
	m_alife_simulator = NULL;
	m_type = eGameIDCoop;
	m_guest_actor_id = 0xffff;
	m_host_registered = false;
}

game_sv_Coop::~game_sv_Coop()
{
}

void game_sv_Coop::Create(shared_str& options)
{
	inherited::Create(options);
	Msg("* Coop: server game created");
}

void game_sv_Coop::Update()
{
	inherited::Update();
}

void game_sv_Coop::OnPlayerConnect(ClientID id_who)
{
	inherited::OnPlayerConnect(id_who);

	xrClientData* CL = m_server->ID_to_client(id_who);
	if (!CL)
		return;

	// The first client to connect is the host.
	// Their actor is already spawned by ALife / level.spawn.
	if (!m_host_registered)
	{
		m_host_client_id = id_who;
		m_host_registered = true;
		Msg("* Coop: host client registered [id=%d]", CL->ID.value());
		return;
	}

	// Any subsequent client is a guest — spawn them a new actor
	if (m_guest_actor_id != 0xffff)
	{
		Msg("! Coop: guest slot already occupied, rejecting client [id=%d]", CL->ID.value());
		return;
	}

	Msg("* Coop: guest client connected [id=%d], spawning actor", CL->ID.value());
	SpawnGuestActor(id_who);
}

void game_sv_Coop::OnPlayerDisconnect(ClientID id_who, LPSTR Name, u16 GameID)
{
	xrClientData* CL = m_server->ID_to_client(id_who);

	// If the disconnecting guest owns the guest actor, destroy it
	if (CL && CL->owner && CL->owner->ID == m_guest_actor_id)
	{
		Msg("* Coop: guest disconnected, destroying guest actor [eid=%d]", m_guest_actor_id);

		NET_Packet P;
		u_EventGen(P, GE_DESTROY, m_guest_actor_id);
		Level().Send(P, net_flags(TRUE, TRUE));

		m_guest_actor_id = 0xffff;
	}

	inherited::OnPlayerDisconnect(id_who, Name, GameID);
}

void game_sv_Coop::SpawnGuestActor(ClientID id_who)
{
	// Find the host actor to get a spawn position near them
	Fvector spawn_pos = {0.f, 0.f, 0.f};
	Fvector spawn_angle = {0.f, 0.f, 0.f};

	if (ai().get_alife())
	{
		CSE_ALifeCreatureActor* host_actor = ai().alife().graph().actor();
		if (host_actor)
		{
			spawn_pos = host_actor->o_Position;
			spawn_angle = host_actor->o_Angle;

			// Offset the guest slightly to the right of the host
			spawn_pos.x += 2.0f;
		}
	}

	// Create the actor server entity through the standard factory path.
	// IsGameTypeSingle() returns true for coop, so the factory will
	// produce CActor + CSE_ALifeCreatureActor (SP variants).
	CSE_Abstract* E = spawn_begin("actor");
	R_ASSERT2(E, "Coop: failed to create actor entity");

	E->o_Position = spawn_pos;
	E->o_Angle = spawn_angle;
	E->s_flags.assign(M_SPAWN_OBJECT_LOCAL | M_SPAWN_OBJECT_ASPLAYER);

	// Set up the creature-actor fields
	CSE_ALifeCreatureActor* actor_se = smart_cast<CSE_ALifeCreatureActor*>(E);
	if (actor_se)
	{
		actor_se->s_team = 0;
		actor_se->s_squad = 0;
		actor_se->s_group = 0;
	}

	CSE_Abstract* spawned = spawn_end(E, id_who);
	if (spawned)
	{
		m_guest_actor_id = spawned->ID;
		Msg("* Coop: guest actor spawned [eid=%d] at (%.1f, %.1f, %.1f)",
			m_guest_actor_id, spawn_pos.x, spawn_pos.y, spawn_pos.z);
	}
	else
	{
		Msg("! Coop: failed to spawn guest actor");
	}
}
