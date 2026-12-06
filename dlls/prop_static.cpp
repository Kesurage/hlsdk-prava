/*
	prop_static.cpp - static decorative model entity (compat for The Last Goodbye)

	Prava's maps (The Last Goodbye, closed-source mod built on Spirit of Half-Life)
	place decorative studio models as "prop_static". The mod's own Windows-only
	game DLL implements it as a simple non-solid studio prop. This clean-room
	implementation uses only the entity's spawnflags/keyvalues as observed from
	the map files: model, skin, body, render attributes and solid flags.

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
// prop_static: a studio model that never moves, never animates.
// Like env_model but with no logic: just Precache -> SetupModel.
// Cheap to save/restore (no fields of its own) and completely inert.
//=================================================================
class CPropStatic : public CBaseAnimating
{
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	virtual int ObjectCaps( void ) { return CBaseAnimating::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

LINK_ENTITY_TO_CLASS( prop_static, CPropStatic );

void CPropStatic::KeyValue( KeyValueData *pkvd )
{
	// everything else (skin, body, rendermode, renderamt, rendercolor,
	// renderfx, sequence, framerate...) is already handled by
	// CBaseEntity/CBaseAnimating's KeyValue
	if( FStrEq( pkvd->szKeyName, "solid" ))
	{
		// BSP-reported solidity: 0 not solid, 2 use bounding box
		pev->spawnflags |= ( atoi( pkvd->szValue ) != 0 ) ? SF_ENVMODEL_SOLID : 0;
		pkvd->fHandled = TRUE;
		return;
	}
	else if( FStrEq( pkvd->szKeyName, "sequence" ))
	{
		pev->sequence = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}

	CBaseAnimating::KeyValue( pkvd );
}

void CPropStatic::Precache( void )
{
	PRECACHE_MODEL( STRING( pev->model ));
}

void CPropStatic::Spawn( void )
{
	Precache();
	SET_MODEL( ENT( pev ), STRING( pev->model ));

	// stay exactly where the mapper put us
	UTIL_SetOrigin( this, pev->origin );
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_NONE;

	// SF_ENVMODEL_DROPTOFLOOR is not used by prop_static; keep solid flag handling
	if( pev->spawnflags & SF_ENVMODEL_SOLID )
		pev->solid = SOLID_BBOX;
	else
		pev->solid = SOLID_NOT;

	// reset sequence timing so frame 0 renders correctly
	ResetSequenceInfo();

	// never think again
	pev->nextthink = 0;
}
