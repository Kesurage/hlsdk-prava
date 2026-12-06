/*
	trigger_videoplayer.cpp - cinematic playback trigger (compat for The Last Goodbye)

	Prava's maps (The Last Goodbye) use "trigger_videoplayer" brush entities to
	start intro cutscenes. The mod's closed-source Windows DLL played an AVI
	fullscreen and then fired its targets. This clean-room implementation:
	  - behaves as a touch/once trigger that fires all its targets,
	    so the map's own cutscene logic (env_fade, camera views, scripted
	    sequences, changelevel) runs as designed;
	  - if the "videofile"/"movie" keyvalue is set, asks the client to play
	    the named video via the engine's "movie" console command (FWGS
	    engines support it; harmless no-op elsewhere).

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 2 of the License, or
	(at your option) any later version.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

class CTriggerVideoPlayer : public CBaseDelay
{
public:
	void Spawn( void );
	void Touch( CBaseEntity *pOther );
	void KeyValue( KeyValueData *pkvd );
	void Think( void );
	virtual int ObjectCaps( void ) { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	string_t m_iszVideoFile;
};

LINK_ENTITY_TO_CLASS( trigger_videoplayer, CTriggerVideoPlayer );

void CTriggerVideoPlayer::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "videofile" ) || FStrEq( pkvd->szKeyName, "movie" ))
	{
		m_iszVideoFile = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerVideoPlayer::Spawn( void )
{
	// solid brush trigger that players walk into
	pev->solid = SOLID_TRIGGER;
	pev->movetype = MOVETYPE_NONE;
	UTIL_SetOrigin( this, pev->origin );
	SET_MODEL( ENT( pev ), STRING( pev->model ));

	// spawnflag 1: keep alive after firing (like trigger_multiple retrigger),
	// spawnflag 2: single fire only (default trigger_once behaviour)
}

void CTriggerVideoPlayer::Think( void )
{
	// delayed fire path
	SUB_UseTargets( m_hActivator, USE_TOGGLE, 0 );
	if( !( pev->spawnflags & 1 ))
		UTIL_Remove( this );
}

void CTriggerVideoPlayer::Touch( CBaseEntity *pOther )
{
	if( !pOther || !( pOther->pev->flags & FL_CLIENT ))
		return;

	// only once unless the map re-enables us
	if( pev->spawnflags & 2 ) // spawnflag 2: wait for retrigger
	{
		if( pev->nextthink > 0 && !( pev->spawnflags & 1 ))
			return;
	}

	if( m_iszVideoFile != 0 && *STRING( m_iszVideoFile ))
	{
		// ask the client console to play the named video; engines without
		// cinematic support (or while connected) just ignore the command
		CLIENT_COMMAND( pOther->edict(), "movie %s\n", STRING( m_iszVideoFile ));
	}

	if( m_flDelay > 0 )
	{
		SetNextThink( m_flDelay );
		m_hActivator = pOther;
		return;
	}

	SUB_UseTargets( pOther, USE_TOGGLE, 0 );

	if( !( pev->spawnflags & 1 ))
	{
		if( pev->spawnflags & 2 )
		{
			pev->nextthink = 0;
			return;
		}
		UTIL_Remove( this );
	}
}
