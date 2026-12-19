#ifndef PROXIMITY_VOICE_H
#define PROXIMITY_VOICE_H
#ifdef _WIN32
#pragma once
#endif

class CBasePlayer;
class CHL2WarsPlayer;
class CCommand;

#ifndef CLIENT_DLL

// +lwvoip. Returns true when this command was the proximity key.
bool Wars_HandleProximityVoiceCommand( CHL2WarsPlayer *pPlayer, const CCommand &args );

// 0: this talker is on team chat, so the caller decides.
// 1: the listener is in range.
// 2: the proximity key is held, and this listener must not hear it.
int Wars_EvaluateProximityVoice( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity );

#endif

#endif
