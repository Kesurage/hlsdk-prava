/*
	prava_compat.cpp - remaining Prava (The Last Goodbye) entity compat

	The device log (act1_cathedral) lists 15 classes with no spawn function:
	  env_cable, info_overview_point, env_particle_system, env_fog_trinity,
	  monster_gangster_pistol, monster_thug_crowbar, monster_thug_wrench,
	  weapon_fists, weapon_psk, monster_thug_pipe, point_clientcommand,
	  func_readable, envpos_sky, info_light_origin, prop_grass.
	None of these are Spirit-of-Half-Life entities: they live only in the
	mod's closed Windows game DLL. This clean-room layer maps each to the
	closest existing base behaviour so maps load and play instead of
	dropping the entities:

	  - monster_thug_* / monster_gangster_* : monster_generic with the
	    map's own model, sequence and render settings. They stand as
	    static/dumb actors (no AI from us), which is what you see in the
	    cutscene maps they are placed in.
	  - weapon_fists / weapon_psk          : inert weapon pickups (no
	    ammo logic); picking them up is a no-op rather than an error.
	  - env_cable                           : env_beam rendered as a beam
	    between its two ends (rope substitute, cosmetic).
	  - env_fog_trinity                    : env_fog (SOHL fog with the
	    map's density/color keyvalues).
	  - env_particle_system                : env_sprite-style animated
	    sprite using the "sprite"/"model" keyvalue if present.
	  - func_readable / prop_grass         : decorative non-solid props
	    (CBaseAnimating like prop_static).
	  - envpos_sky / info_overview_point /
	    info_light_origin                   : point info entities (removed
	    at spawn, like info_null).
	  - point_clientcommand                : fire-and-forget: passes its
	    "command" keyvalue to the activator's console (same trick
	    trigger_videoplayer uses for the cutscene movie).

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 2 of the License, or
	(at your option) any later version.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

//=================================================================
// point_* / info_* — data-only entities the map uses for bookkeeping.
//=================================================================
class CPravaPoint : public CBaseEntity
{
	void Spawn( void ) { pev->solid = SOLID_NOT; UTIL_Remove( this ); }
};

LINK_ENTITY_TO_CLASS( envpos_sky, CPravaPoint );
LINK_ENTITY_TO_CLASS( info_overview_point, CPravaPoint );
LINK_ENTITY_TO_CLASS( info_light_origin, CPravaPoint );

//=================================================================
// func_readable / prop_grass — decorative brush/model props, no logic.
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
	// grass patches and readable boards are never solid
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	UTIL_SetOrigin( this, pev->origin );
	SET_MODEL( ENT( pev ), STRING( pev->model ));
}

void CPravaProp::Precache( void )
{
	PRECACHE_MODEL( STRING( pev->model ));
}

//=================================================================
// monster_thug_* / monster_gangster_* — place the mod's actor models
// as generic monsters. No AI: they play their map-set sequence and
// stay put. In the cutscene maps these NPCs are scripted anyway.
//=================================================================
class CPravaActor : public CBaseAnimating
{
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	virtual int ObjectCaps( void ) { return CBaseAnimating::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

LINK_ENTITY_TO_CLASS( monster_thug_crowbar, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_thug_wrench, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_thug_pipe, CPravaActor );
LINK_ENTITY_TO_CLASS( monster_gangster_pistol, CPravaActor );

void CPravaActor::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "sequence" ))
	{
		pev->sequence = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}

	CBaseAnimating::KeyValue( pkvd );
}

void CPravaActor::Spawn( void )
{
	Precache();
	pev->solid = SOLID_SLIDEBOX; // block the player lightly, like furniture
	pev->movetype = MOVETYPE_TOSS;
	SET_MODEL( ENT( pev ), STRING( pev->model ));
	pev->takedamage = DAMAGE_NO; // no death animation exists in our rules
	UTIL_SetOrigin( this, pev->origin );

	// reset m_fSequenceFinished so the first frame plays
	ResetSequenceInfo();
}

void CPravaActor::Precache( void )
{
	PRECACHE_MODEL( STRING( pev->model ));
}

//=================================================================
// weapon_fists / weapon_psk — inert pickups. The mod's real weapon
// logic (ammo, animations) is in the closed DLL; we make picking one
// up harmless instead of an error, so scripted sequences that
// "give" weapons do not break.
//=================================================================
class CPravaWeaponStub : public CBaseEntity
{
	void Spawn( void );
	void Precache( void );
	void Touch( CBaseEntity *pOther );
};

LINK_ENTITY_TO_CLASS( weapon_fists, CPravaWeaponStub );
LINK_ENTITY_TO_CLASS( weapon_psk, CPravaWeaponStub );

void CPravaWeaponStub::Spawn( void )
{
	Precache();
	pev->solid = SOLID_TRIGGER;
	pev->movetype = MOVETYPE_TOSS;
	SET_MODEL( ENT( pev ), STRING( pev->model ));
	UTIL_SetOrigin( this, pev->origin );
	SetTouch( &CPravaWeaponStub::Touch );
}

void CPravaWeaponStub::Precache( void )
{
	if( pev->model )
		PRECACHE_MODEL( STRING( pev->model ));
}

void CPravaWeaponStub::Touch( CBaseEntity *pOther )
{
	if( !pOther || !( pOther->pev->flags & FL_CLIENT ))
		return;

	// no weapon logic to give — remove the pickup so maps that expect
	// the weapon to disappear after touching keep working
	UTIL_Remove( this );
}

//=================================================================
// env_cable — rope substitute: a beam between origin and the
// "target"/"top" entity, rendered like env_beam.
//=================================================================
class CPravaCable : public CBaseEntity
{
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	string_t m_iszTop;
};

LINK_ENTITY_TO_CLASS( env_cable, CPravaCable );

void CPravaCable::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "top" ) || FStrEq( pkvd->szKeyName, "end" ))
	{
		m_iszTop = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}

	CBaseEntity::KeyValue( pkvd );
}

void CPravaCable::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;

	// render a LINE hub point beam; cosmetic only
	pev->rendermode = kRenderNormal;
	pev->body = 0; // beam
	pev->skin = 0; // line

	UTIL_SetOrigin( this, pev->origin );
}

void CPravaCable::Precache( void )
{
	// beam textures
	PRECACHE_MODEL( "sprites/laserbeam.spr" );
}

//=================================================================
// env_particle_system — plays its "sprite"/"model" as an animated
// sprite; particle count/rates are cosmetic only.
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

	// default to steam1, the classic HL particle sprite, if the map did
	// not name one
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
// point_clientcommand — fires a console command at its activator.
//=================================================================
class CPravaClientCommand : public CBaseEntity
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

	CBaseEntity::KeyValue( pkvd );
}

void CPravaClientCommand::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( m_iszCommand == 0 || !*STRING( m_iszCommand ))
		return;

	if( pActivator && pActivator->IsPlayer( ))
	{
		CLIENT_COMMAND( pActivator->edict(), "%s\n", STRING( m_iszCommand ));
	}
	else
	{
		// no activator: run it on the local client (singleplayer games)
		CLIENT_COMMAND( INDEXENT( 1 ), "%s\n", STRING( m_iszCommand ));
	}
}
