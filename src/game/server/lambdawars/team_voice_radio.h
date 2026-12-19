//====== Lambda AI Works ======================================================//
//
// Team-voice radio clicks.
//
// The game Python chooses the sound. This only tells it that a voice
// packet arrived. Current main has no separate proximity channel.
//
//=============================================================================//

#ifndef TEAM_VOICE_RADIO_H
#define TEAM_VOICE_RADIO_H
#ifdef _WIN32
#pragma once
#endif

class CHL2WarsPlayer;

void Wars_NoteTeamVoiceTransmit( CHL2WarsPlayer *pPlayer );

#endif
