//====== Lambda AI Works ======================================================//
//
// Proximity voice.
//
// +voicerecord stays the flat team channel. +lwvoip is a second key that
// talks from the controlled unit. Enemies in range can hear it, and it cuts
// off at sv_lwvoip_distance. Holding the key with no unit does not fall
// through into team chat.
//
// The engine decides who hears whom. This file only answers that question
// and switches the channel before the microphone opens.
//
//=============================================================================//

#include "cbase.h"
#include "proximity_voice.h"

#ifndef CLIENT_DLL
#include "hl2wars_player.h"
#include "voice_gamemgr.h"
#endif

#include "tier0/memdbgon.h"

ConVar sv_lwvoip_distance( "sv_lwvoip_distance", "2000", FCVAR_REPLICATED | FCVAR_NOTIFY,
	"Map units at which proximity voice from a controlled unit cuts off.", true, 0.0f, false, 0.0f );

#ifndef CLIENT_DLL

bool Wars_HandleProximityVoiceCommand( CHL2WarsPlayer *pPlayer, const CCommand &args )
{
	if ( !pPlayer || V_stricmp( args[0], "lwvoip" ) != 0 )
		return false;

	bool bOn = args.ArgC() > 1 && atoi( args[1] ) != 0;
	pPlayer->SetProximityVoice( bOn );

	// Masks normally refresh every 0.3s. Passing a full interval rebuilds them
	// now, so the first samples are already proximity and not team voice.
	if ( GetVoiceGameMgr() )
		GetVoiceGameMgr()->Update( 1.0 );

	// The client opens the microphone only after this reply.
	if ( bOn && pPlayer->GetControlledUnit() )
		engine->ClientCommand( pPlayer->edict(), "lwvoip_go" );

	return true;
}

int Wars_EvaluateProximityVoice( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity )
{
	CHL2WarsPlayer *pTalkerWars = ToHL2WarsPlayer( pTalker );
	if ( !pTalkerWars || !pTalkerWars->IsProximityVoice() )
		return 0;

	CBaseEntity *pTalkerUnit = pTalkerWars->GetControlledUnit();
	if ( !pTalkerUnit )
		return 2;

	bProximity = true;

	CHL2WarsPlayer *pListenerWars = ToHL2WarsPlayer( pListener );
	CBaseEntity *pListenerUnit = pListenerWars ? pListenerWars->GetControlledUnit() : NULL;
	Vector vListen = pListenerUnit ? pListenerUnit->WorldSpaceCenter() : pListener->EyePosition();
	if ( ( pTalkerUnit->WorldSpaceCenter() - vListen ).Length2D() > sv_lwvoip_distance.GetFloat() )
		return 2;

	return 1;
}

#endif
