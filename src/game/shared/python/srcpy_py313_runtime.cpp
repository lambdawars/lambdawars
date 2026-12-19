//====== Lambda AI Works ======================================================//
//
// Unpacks the Python 3.13 runtime stored in this game DLL.
//
// Windows can load a module only from a file. The packed standard library and
// extension modules are written to a cache beside client.dll or server.dll.
// python313.dll and python3_s.dll stay next to the executable, because the
// game DLLs import Python data symbols and those two files have to be present
// before the game DLLs load. Game scripts stay in lambdawars\python.
//
//=============================================================================//

#include "cbase.h"
#include "srcpy_py313.h"
#include "srcpy_py313_pack.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include "tier0/memdbgon.h"

#ifdef _WIN32

static wchar_t s_runtimeDir[MAX_PATH];
static bool s_runtimeReady = false;

static bool ThisModule( HMODULE *pModule )
{
	return GetModuleHandleExW(
		GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>( &ThisModule ),
		pModule ) != 0;
}

static bool ModuleDirectory( HMODULE module, wchar_t *pDir, int nDir )
{
	wchar_t path[MAX_PATH];
	DWORD n = GetModuleFileNameW( module, path, MAX_PATH );
	if ( !n || n >= MAX_PATH )
		return false;
	wchar_t *pSlash = wcsrchr( path, L'\\' );
	if ( !pSlash )
		return false;
	*pSlash = 0;
	wcsncpy( pDir, path, nDir );
	pDir[nDir - 1] = 0;
	return true;
}

static bool ReadU16( const unsigned char *pData, DWORD nData, DWORD *pOffset, unsigned short *pValue )
{
	if ( *pOffset + 2 > nData )
		return false;
	*pValue = (unsigned short)( pData[*pOffset] | ( pData[*pOffset + 1] << 8 ) );
	*pOffset += 2;
	return true;
}

static bool ReadU32( const unsigned char *pData, DWORD nData, DWORD *pOffset, unsigned int *pValue )
{
	if ( *pOffset + 4 > nData )
		return false;
	*pValue = (unsigned int)pData[*pOffset]
		| ( (unsigned int)pData[*pOffset + 1] << 8 )
		| ( (unsigned int)pData[*pOffset + 2] << 16 )
		| ( (unsigned int)pData[*pOffset + 3] << 24 );
	*pOffset += 4;
	return true;
}

static bool WriteWholeFile( const wchar_t *pPath, const unsigned char *pBytes, unsigned int nBytes )
{
	HANDLE file = CreateFileW( pPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if ( file == INVALID_HANDLE_VALUE )
		return false;
	DWORD written = 0;
	BOOL ok = WriteFile( file, pBytes, nBytes, &written, NULL );
	CloseHandle( file );
	return ok && written == nBytes;
}

static bool FileMatches( const wchar_t *pPath, unsigned int nBytes )
{
	WIN32_FILE_ATTRIBUTE_DATA info;
	if ( !GetFileAttributesExW( pPath, GetFileExInfoStandard, &info ) )
		return false;
	if ( info.nFileSizeHigh != 0 )
		return false;
	return info.nFileSizeLow == nBytes;
}

static bool UnpackRuntime( HMODULE module, const wchar_t *pRuntimeDir )
{
	HRSRC resource = FindResourceW( module, MAKEINTRESOURCEW( IDR_SRCPY_PY313_RUNTIME ), MAKEINTRESOURCEW( 10 ) );
	if ( !resource )
	{
		Warning( "Python 3.13 runtime resource is missing\n" );
		return false;
	}
	HGLOBAL loaded = LoadResource( module, resource );
	DWORD nData = SizeofResource( module, resource );
	const unsigned char *pData = (const unsigned char *)LockResource( loaded );
	if ( !pData || nData < 12 )
	{
		Warning( "Python 3.13 runtime resource is empty\n" );
		return false;
	}
	if ( memcmp( pData, "LWPY3131", 8 ) != 0 )
	{
		Warning( "Python 3.13 runtime resource has the wrong header\n" );
		return false;
	}

	DWORD offset = 8;
	unsigned int nFiles = 0;
	if ( !ReadU32( pData, nData, &offset, &nFiles ) || nFiles == 0 || nFiles > 128 )
	{
		Warning( "Python 3.13 runtime resource has a bad file count\n" );
		return false;
	}

	if ( !CreateDirectoryW( pRuntimeDir, NULL ) && GetLastError() != ERROR_ALREADY_EXISTS )
	{
		Warning( "Python 3.13 runtime cache could not be created\n" );
		return false;
	}

	for ( unsigned int i = 0; i < nFiles; ++i )
	{
		unsigned short nName = 0;
		unsigned int nBytes = 0;
		if ( !ReadU16( pData, nData, &offset, &nName ) || nName == 0 || nName >= MAX_PATH || offset + nName > nData )
			return false;

		char nameUtf8[MAX_PATH];
		memcpy( nameUtf8, pData + offset, nName );
		nameUtf8[nName] = 0;
		offset += nName;
		if ( strchr( nameUtf8, '\\' ) || strchr( nameUtf8, '/' ) || strstr( nameUtf8, ".." ) )
			return false;
		if ( !ReadU32( pData, nData, &offset, &nBytes ) || offset + nBytes > nData )
			return false;

		wchar_t nameWide[MAX_PATH];
		if ( !MultiByteToWideChar( CP_UTF8, 0, nameUtf8, -1, nameWide, MAX_PATH ) )
			return false;

		wchar_t dest[MAX_PATH];
		_snwprintf( dest, MAX_PATH, L"%s\\%s", pRuntimeDir, nameWide );
		dest[MAX_PATH - 1] = 0;
		if ( !FileMatches( dest, nBytes ) && !WriteWholeFile( dest, pData + offset, nBytes ) )
		{
			Warning( "Python 3.13 runtime file could not be written: %s\n", nameUtf8 );
			return false;
		}
		offset += nBytes;
	}
	return true;
}

bool SrcPy_PrepareEmbeddedRuntime( void )
{
	if ( s_runtimeReady )
		return true;

	HMODULE module = NULL;
	wchar_t moduleDir[MAX_PATH];
	if ( !ThisModule( &module ) || !ModuleDirectory( module, moduleDir, MAX_PATH ) )
	{
		Warning( "Python 3.13 runtime could not find this game DLL\n" );
		return false;
	}

#ifdef CLIENT_DLL
	_snwprintf( s_runtimeDir, MAX_PATH, L"%s\\py313_client", moduleDir );
#else
	_snwprintf( s_runtimeDir, MAX_PATH, L"%s\\py313_server", moduleDir );
#endif
	s_runtimeDir[MAX_PATH - 1] = 0;

	if ( !UnpackRuntime( module, s_runtimeDir ) )
		return false;

	s_runtimeReady = true;
	return true;
}

const wchar_t *SrcPy_EmbeddedRuntimeDir( void )
{
	return s_runtimeDir;
}

#else

bool SrcPy_PrepareEmbeddedRuntime( void )
{
	return true;
}

const wchar_t *SrcPy_EmbeddedRuntimeDir( void )
{
	return L"";
}

#endif // _WIN32
