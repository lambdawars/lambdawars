//====== Lambda AI Works ======================================================//
//
// Python 3.13 embedding.
//
// The game used to statically link Python 3.4 and replace its builtin table.
// 3.13 stays the stock DLL, so that table and the frozen importlib stay inside
// the DLL. The runtime itself is packed into client.dll and server.dll.
//
//=============================================================================//

#ifndef SRCPY_PY313_H
#define SRCPY_PY313_H

#ifdef _WIN32
#pragma once
#endif

// Unpacks the standard library and extension modules stored in this DLL.
bool SrcPy_PrepareEmbeddedRuntime( void );

// Directory that holds the unpacked standard library and binary modules.
const wchar_t *SrcPy_EmbeddedRuntimeDir( void );

// Starts the stock 3.13 interpreter. Game modules must already be appended.
bool SrcPy_InitializeEmbeddedInterpreter( int verbose, bool optimize );

#endif
