//====== Lambda AI Works ======================================================//
//
// Python 3.13 embedding.
//
// The game used to statically link Python 3.4, so client.dll and server.dll
// each had a private interpreter. One shared python313.dll collapses those:
// the builtin table, sys.modules, and the isclient/isserver flags become
// process-global while each DLL still has its own Boost converters. The
// client keeps python313.dll. The server links python3_s.dll (the same
// binary under another name) and reads its standard library from python_server
// so its extension modules bind to that copy instead of the client's.
//
//=============================================================================//

#include "cbase.h"
#include "srcpy_py313.h"
#include "filesystem.h"

#include "Python.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include "tier0/memdbgon.h"

#ifdef _WIN32

static void WideFromUtf8( const char *pUtf8, wchar_t *pWide, int nWide )
{
	if ( !pUtf8 || !pUtf8[0] )
	{
		pWide[0] = 0;
		return;
	}
	if ( !MultiByteToWideChar( CP_UTF8, 0, pUtf8, -1, pWide, nWide ) )
		pWide[0] = 0;
}

static void ExeDirectory( wchar_t *pDir, int nDir )
{
	wchar_t path[MAX_PATH];
	DWORD n = GetModuleFileNameW( NULL, path, MAX_PATH );
	if ( !n || n >= MAX_PATH )
	{
		pDir[0] = 0;
		return;
	}
	wchar_t *pSlash = wcsrchr( path, L'\\' );
	if ( !pSlash )
	{
		pDir[0] = 0;
		return;
	}
	*pSlash = 0;
	wcsncpy( pDir, path, nDir );
	pDir[nDir - 1] = 0;
}

static bool AppendPath( PyConfig *pConfig, const wchar_t *pPath )
{
	if ( !pPath || !pPath[0] )
		return true;
	PyStatus status = PyWideStringList_Append( &pConfig->module_search_paths, pPath );
	return !PyStatus_Exception( status );
}

#endif // _WIN32

bool SrcPy_InitializeEmbeddedInterpreter( int verbose, bool optimize )
{
#ifndef _WIN32
	Py_InitializeEx( 0 );
	return true;
#else
	wchar_t exeDir[MAX_PATH];
	wchar_t stdlibZip[MAX_PATH];
	wchar_t gamePython[MAX_PATH];
	char gamePythonUtf8[MAX_PATH];

	ExeDirectory( exeDir, MAX_PATH );
#ifdef CLIENT_DLL
	// Binary modules next to the executable import python313.dll.
	const wchar_t *pRuntimeDir = exeDir;
#else
	// Patched copies of those modules live here and import python3_s.dll.
	wchar_t serverRuntime[MAX_PATH];
	_snwprintf( serverRuntime, MAX_PATH, L"%s\\python_server", exeDir );
	const wchar_t *pRuntimeDir = serverRuntime;
#endif
	_snwprintf( stdlibZip, MAX_PATH, L"%s\\python313.zip", pRuntimeDir );

	gamePythonUtf8[0] = 0;
	if ( filesystem )
		filesystem->RelativePathToFullPath( "python", "MOD", gamePythonUtf8, sizeof( gamePythonUtf8 ) );
	WideFromUtf8( gamePythonUtf8, gamePython, MAX_PATH );

	PyStatus status;
	PyConfig config;
	PyConfig_InitIsolatedConfig( &config );

	config.site_import = 0;
	config.install_signal_handlers = 0;
	config.parse_argv = 0;
	config.use_environment = 0;
	config.configure_c_stdio = 0;
	config.optimization_level = optimize ? 1 : 0;
	config.verbose = verbose > 0 ? verbose : 0;
	config.module_search_paths_set = 1;

	status = PyConfig_SetString( &config, &config.home, pRuntimeDir );
	if ( PyStatus_Exception( status ) )
	{
		PyConfig_Clear( &config );
		Warning( "Python 3.13 home path failed: %s\n", status.err_msg ? status.err_msg : "" );
		return false;
	}

	// The zip is the 3.13 standard library. pRuntimeDir holds the binary modules
	// for this DLL's interpreter. The mod python directory is the game scripts.
	// The old python/Lib tree is 3.4 and must not be on the path.
	if ( !AppendPath( &config, stdlibZip ) || !AppendPath( &config, pRuntimeDir ) || !AppendPath( &config, gamePython ) )
	{
		PyConfig_Clear( &config );
		Warning( "Python 3.13 module path failed\n" );
		return false;
	}

	status = Py_InitializeFromConfig( &config );
	PyConfig_Clear( &config );
	if ( PyStatus_Exception( status ) )
	{
		Warning( "Python 3.13 failed to start: %s\n", status.err_msg ? status.err_msg : "" );
		return false;
	}
	return true;
#endif
}
