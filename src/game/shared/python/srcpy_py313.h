//====== Lambda AI Works ======================================================//
//
// Python 3.13 embedding.
//
// The game used to statically link Python 3.4 and replace its builtin table.
// 3.13 stays the stock DLL, so that table and the frozen importlib stay inside
// the DLL. This file only starts that interpreter and points it at the game
// scripts plus the 3.13 standard library shipped next to the executable.
//
//=============================================================================//

#ifndef SRCPY_PY313_H
#define SRCPY_PY313_H

#ifdef _WIN32
#pragma once
#endif

// Starts the stock 3.13 interpreter. Game modules must already be appended.
bool SrcPy_InitializeEmbeddedInterpreter( int verbose, bool optimize );

#endif
