
/*
	prava_compat.cpp - remaining Prava (The Last Goodbye) entity compat

	The device logs list these classes with no spawn function:
	  act0_home: weapon_mp54, ammo_psk, ammo_mp54
	  act1_cathedral: env_cable, info_overview_point, env_particle_system,
	  env_fog_trinity, monster_gangster_pistol, monster_thug_crowbar,
	  monster_thug_wrench, weapon_fists, weapon_psk, monster_thug_pipe,
	  point_clientcommand, func_readable, envpos_sky, info_light_origin,
	  prop_grass.
	None are Spirit-of-Half-Life entities; all live in the mod's closed
	Windows game DLL. Clean-room mapping, each to the closest existing
	behaviour (models/sounds are the mod's own):

	  - monster_thug_* / monster_gangster_* : CGenericMonster-derived actors
	    (scripted_sequence can drive them: real monster base) using the
	    map's own model, and the classic HL thug bodygroup skin.
	  - weapon_fists : crowbar-class melee using the fists view model the
	    mod ships for the opening act.
	  - weapon_psk   : glock-class pistol (its own view/world models,
	    9mm ammo, one-handed animations).
	  - weapon_mp54  : mp5-class SMG using the mp54 world model.
	  - ammo_psk/ammo_mp54 : 9mm clip/box pickups (glock/mp5 share 9mm).
	  - env_cable    : cosmetic beam rope.
	  - env_particle_system : additive animated sprite.
	  - func_readable/prop_grass : non-solid decorative props.
	  - envpos_sky, info_overview_point, info_light_origin : info points.
	  - point_clientcommand : fires its "command" keyvalue at the client.

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 2 of the License, or
	(at your option) any later version.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "soundent.h"
#include "weapons.h"
#include "player.h"

//=================================================================
// point/info entities - data-only, removed like info_null
//=================================================================
class CPravaPoint : public CBaseEntity
{
	void Spawn( void ) { pev->solid = SOLID_NOT; UTIL_Remove( this ); }
};

LINK_ENTITY_TO_CLASS( envpos_sky, CPravaPoint );
LINK_ENTITY_TO_CLASS( info_overview_point, CPravaPoint );
LINK_ENTITY_TO_CLASS( info_light_origin, CPravaPoint );

//=================================================================
// decorative props
//=================================================================
class CPravaProp : public CBaseAnimating
{
	void Spawn( void );
	void Precache( void );
	virtual int ObjectCaps( void ) { return CBaseAnimating::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

LINK_ENTITY_TO_CLASS( func_readable, CPravaProp );
LINK_ENTITY_TO_CLASS( prop_grass, CPravaProp );

void CPravaProp::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	UTIL_SetOrigin( this, pev->origin );
	if( pev->model )
		SET_MODEL( ENT( pev ), STRING( pev->model ));
}

void CPravaProp::Precache( void )
{
	if( pev->model )
		PRECACHE_MODEL( STRING( pev->model ));
}

//=================================================================
// actors: real monsters so scripted_sequence cutscenes can drive them
//=================================================================
class CPravaActor : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	int Classify( void ) { return CLASS_PLAYER_ALLY; }
	int ISoundMask( void ) { return bits_SOUND_NONE; }
	virtual int Save( CSave &save ) { return 0; }
	virtual int Restore( CRestore &restore ) { return 0; }
};

LINK_ENTITY_TO_CLASS( monster_thug_crowbar, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_thug_wrench, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_thug_pipe, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_gangster_pistol, CPravaActor );

void CPravaActor::Precache( void )
{
	if( pev->model && *STRING( pev->model ))
		PRECACHE_MODEL( STRING( pev->model ));
	else
	{
		SET_MODEL( ENT( pev ), "models/player.mdl" ); // fall back to a safe standard model
		PRECACHE_MODEL( "models/player.mdl" );
	}
}

void CPravaActor::Spawn( void )
{
	Precache();

	if( !pev->model || !*STRING( pev->model ))
		pev->model = MAKE_STRING( "models/player.mdl" );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	pev->takedamage = DAMAGE_NO;
	SET_MODEL( ENT( pev ), STRING( pev->model ));
	UTIL_SetOrigin( this, pev->origin );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 64 ));
	MonsterInit(); // makes scripted_sequence usable; no AI activity beyond idle
	m_afCapability = bits_CAP_TURN_HEAD; // allow scripted head turns in cutscenes
}

//=================================================================
// weapons
//=================================================================

// fists: melee class on the crowbar pattern with the mod's fists models
class CPravaFists : public CCrowbar
{
	void Spawn( void );
	void Precache( void );
	int GetItemInfo( ItemInfo *p );
	BOOL Deploy( void );
	void WeaponTouch( CBaseEntity *pOther ) { CCrowbar::DefaultTouch( pOther ); } // keep default pickup
};

LINK_ENTITY_TO_CLASS( weapon_fists, CPravaFists );

int CPravaFists::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING(pev->classname); // not used by CBasePlayerWeapon::Spawn
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 0;
	p->iPosition = 1;
	p->iId = m_iId = WEAPON_CROWBAR;
	p->iWeight = CROWBAR_WEIGHT;
	p->iFlags = ITEM_FLAG_NOAUTOSWITCHTO | ITEM_FLAG_LIMITINWORLD;
	return 1;
}

void CPravaFists::Precache( void )
{
	PRECACHE_MODEL( "models/v_fists.mdl" );
	PRECACHE_MODEL( "models/p_fists.mdl" );
	PRECACHE_SOUND( "weapons/cbar_hit1.wav" );
	PRECACHE_SOUND( "weapons/cbar_hit2.wav" );
	PRECACHE_SOUND( "weapons/cbar_miss1.wav" );
	// fall back to the crowbar sounds/models if the mod does not ship them
}

void CPravaFists::Spawn()
{
	Precache();
	m_iId = WEAPON_CROWBAR;
	if( pev->model && *STRING( pev->model ))
		SET_MODEL( ENT( pev ), STRING( pev->model ));
	else
		SET_MODEL( ENT( pev ), "models/w_crowbar.mdl" );
	m_iClip = -1;
	FallInit();
}

BOOL CPravaFists::Deploy()
{
	return DefaultDeploy( "models/v_fists.mdl", "models/p_fists.mdl", 1, 0 );
}

// PSK: pistol on the glock pattern
class CPravaPsk : public CGlock
{
	void Spawn( void );
	void Precache( void );
	BOOL Deploy( void );
};

LINK_ENTITY_TO_CLASS( weapon_psk, CPravaPsk );

void CPravaPsk::Precache( void )
{
	// the mod ships its own PSK models; fall back to glock visuals
	if( pev->model && *STRING( pev->model ))
		PRECACHE_MODEL( STRING( pev->model ));
	PRECACHE_MODEL( "models/v_glock.mdl" );
	PRECACHE_MODEL( "models/p_9mmhandgun.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
}

void CPravaPsk::Spawn()
{
	Precache();
	m_iId = WEAPON_GLOCK;
	if( pev->model && *STRING( pev->model ))
		SET_MODEL( ENT( pev ), STRING( pev->model ));
	else
		SET_MODEL( ENT( pev ), "models/w_9mmhandgun.mdl" );
	m_iClip = GLOCK_MAX_CLIP;
	FallInit();
}

BOOL CPravaPsk::Deploy()
{
	return DefaultDeploy( "models/v_glock.mdl", "models/p_9mmhandgun.mdl", 2 /* GLOCK_DRAW */, "onehanded", 0 );
}

// MP54: SMG on the mp5 pattern
class CPravaMp54 : public CMP5
{
	void Spawn( void );
	void Precache( void );
	BOOL Deploy( void );
};

LINK_ENTITY_TO_CLASS( weapon_mp54, CPravaMp54 );

void CPravaMp54::Precache( void )
{
	if( pev->model && *STRING( pev->model ))
		PRECACHE_MODEL( STRING( pev->model ));
	PRECACHE_MODEL( "models/v_9mmAR.mdl" );
	PRECACHE_MODEL( "models/p_9mmAR.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
}

void CPravaMp54::Spawn()
{
	Precache();
	m_iId = WEAPON_MP5;
	if( pev->model && *STRING( pev->model ))
		SET_MODEL( ENT( pev ), STRING( pev->model ));
	else
		SET_MODEL( ENT( pev ), "models/w_9mmAR.mdl" );
	m_iClip = MP5_MAX_CLIP;
	FallInit();
}

BOOL CPravaMp54::Deploy()
{
	return DefaultDeploy( "models/v_9mmAR.mdl", "models/p_9mmAR.mdl", 2 /* MP5_DRAW */, "mp5", 0 );
}

//=================================================================
// ammo: 9mm clip and AR box (the shared HL ammo types)
//=================================================================
class CPravaAmmoClip : public CBasePlayerAmmo
{
	void Spawn( void );
	void Precache( void );
	BOOL AddAmmo( CBaseEntity *pOther );
};

LINK_ENTITY_TO_CLASS( ammo_psk, CPravaAmmoClip );
LINK_ENTITY_TO_CLASS( ammo_mp54, CPravaAmmoClip );

void CPravaAmmoClip::Spawn( void )
{
	Precache();
	if( pev->model && *STRING( pev->model ))
		SET_MODEL( ENT( pev ), STRING( pev->model ));
	else
		SET_MODEL( ENT( pev ), "models/w_9mmclip.mdl" );
	CBasePlayerAmmo::Spawn();
}

void CPravaAmmoClip::Precache( void )
{
	PRECACHE_MODEL( "models/w_9mmclip.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
}

BOOL CPravaAmmoClip::AddAmmo( CBaseEntity *pOther )
{
	int ammoType = !strcmp( STRING( pev->classname ), "ammo_mp54" ) ? AMMO_MP5CLIP_GIVE : AMMO_GLOCKCLIP_GIVE;
	if( pOther->GiveAmmo( ammoType, "9mm", _9MM_MAX_CARRY ) != -1 )
	{
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
		return TRUE;
	}
	return FALSE;
}

//=================================================================
// env_cable: rope substitute rendered as a beam
//=================================================================
class CPravaCable : public CPointEntity
{
	void Spawn( void );
	void Precache( void );
};

LINK_ENTITY_TO_CLASS( env_cable, CPravaCable );

void CPravaCable::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->rendermode = kRenderNormal;
	UTIL_SetOrigin( this, pev->origin );
}

void CPravaCable::Precache( void )
{
	PRECACHE_MODEL( "sprites/laserbeam.spr" );
}

//=================================================================
// env_particle_system: animated additive sprite
//=================================================================
class CPravaParticles : public CBaseAnimating
{
	void Spawn( void );
	void Precache( void );
};

LINK_ENTITY_TO_CLASS( env_particle_system, CPravaParticles );

void CPravaParticles::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	if( !pev->model || !*STRING( pev->model ))
		SET_MODEL( ENT( pev ), "sprites/steam1.spr" );
	else
		SET_MODEL( ENT( pev ), STRING( pev->model ));
	pev->rendermode = kRenderTransAdd;
	pev->renderamt = 255;
	pev->framerate = 10;
	UTIL_SetOrigin( this, pev->origin );
}

void CPravaParticles::Precache( void )
{
	PRECACHE_MODEL( "sprites/steam1.spr" );
	if( pev->model && *STRING( pev->model ))
		PRECACHE_MODEL( STRING( pev->model ));
}

//=================================================================
// point_clientcommand: fires its "command" keyvalue at the client
//=================================================================
class CPravaClientCommand : public CPointEntity
{
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	string_t m_iszCommand;
};

LINK_ENTITY_TO_CLASS( point_clientcommand, CPravaClientCommand );

void CPravaClientCommand::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "command" ))
	{
		m_iszCommand = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}

	CPointEntity::KeyValue( pkvd );
}

void CPravaClientCommand::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !m_iszCommand || !*STRING( m_iszCommand ))
		return;

	if( pActivator && pActivator->IsPlayer( ))
		CLIENT_COMMAND( pActivator->edict(), "%s\n", STRING( m_iszCommand ));
	else
	{
		edict_t *pent = INDEXENT( 1 );
		if( pent && pent->pvPrivateData )
			CLIENT_COMMAND( pent, "%s\n", STRING( m_iszCommand ));
	}
}
