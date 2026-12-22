/*
  Copyright (C) 2011 Birunthan Mohanathas (www.poiru.net)
  Copyright (C) 2026 The LCDHost Revival contributors

  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  as published by the Free Software Foundation; either version 2
  of the License, or (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#include "PlayerITunes.h"
#include <QDebug>
#include <QFile>

#include <algorithm>
#include <vector>

CPlayer* CPlayerITunes::c_Player = NULL;
 HINSTANCE g_Instance;

namespace {

// Values of the automation interface of iTunes.
const long PlayerStateStopped = 0;      // then 1 playing, 2 fast forward, 3 rewind
const long ArtworkFormatJPEG = 1;
const long ArtworkFormatPNG = 2;
const long ArtworkFormatBMP = 3;

class Variant
{
public:
	Variant() { VariantInit(&v); }
	~Variant() { VariantClear(&v); }
	VARIANT v;
private:
	Variant(const Variant&);
	Variant& operator=(const Variant&);
};

// Calls a member of an automation object by name. args are in their
// natural order; flags is DISPATCH_METHOD, DISPATCH_PROPERTYGET or
// DISPATCH_PROPERTYPUT.
HRESULT DispatchInvoke(IDispatch* object, const wchar_t* name, WORD flags, VARIANT* result,
					   const VARIANT* args = NULL, UINT argCount = 0)
{
	if (!object)
		return E_POINTER;
	DISPID dispid;
	LPOLESTR member = const_cast<LPOLESTR>(name);
	HRESULT hr = object->GetIDsOfNames(IID_NULL, &member, 1, LOCALE_USER_DEFAULT, &dispid);
	if (FAILED(hr))
		return hr;

	// DISPPARAMS lists the arguments from the last to the first.
	std::vector<VARIANT> reversed(args, args + argCount);
	std::reverse(reversed.begin(), reversed.end());
	DISPID putId = DISPID_PROPERTYPUT;
	DISPPARAMS params = { reversed.empty() ? NULL : &reversed[0], NULL, argCount, 0 };
	if (flags & DISPATCH_PROPERTYPUT)
	{
		params.rgdispidNamedArgs = &putId;
		params.cNamedArgs = 1;
	}
	return object->Invoke(dispid, IID_NULL, LOCALE_USER_DEFAULT, flags, &params, result, NULL, NULL);
}

std::wstring GetString(IDispatch* object, const wchar_t* name)
{
	Variant result;
	if (FAILED(DispatchInvoke(object, name, DISPATCH_PROPERTYGET, &result.v)) ||
		FAILED(VariantChangeType(&result.v, &result.v, 0, VT_BSTR)) || !result.v.bstrVal)
		return std::wstring();
	return std::wstring(result.v.bstrVal, SysStringLen(result.v.bstrVal));
}

bool GetLong(IDispatch* object, const wchar_t* name, long* value)
{
	Variant result;
	if (FAILED(DispatchInvoke(object, name, DISPATCH_PROPERTYGET, &result.v)) ||
		FAILED(VariantChangeType(&result.v, &result.v, 0, VT_I4)))
		return false;
	*value = result.v.lVal;
	return true;
}

bool GetBool(IDispatch* object, const wchar_t* name, bool* value)
{
	Variant result;
	if (FAILED(DispatchInvoke(object, name, DISPATCH_PROPERTYGET, &result.v)) ||
		FAILED(VariantChangeType(&result.v, &result.v, 0, VT_BOOL)))
		return false;
	*value = result.v.boolVal != VARIANT_FALSE;
	return true;
}

// An object property (or, with arguments, an item of a collection). The
// caller releases it; NULL if there is none.
IDispatch* GetDispatch(IDispatch* object, const wchar_t* name, const VARIANT* args = NULL, UINT argCount = 0)
{
	Variant result;
	const WORD flags = argCount ? WORD(DISPATCH_METHOD | DISPATCH_PROPERTYGET) : WORD(DISPATCH_PROPERTYGET);
	if (FAILED(DispatchInvoke(object, name, flags, &result.v, args, argCount)) ||
		result.v.vt != VT_DISPATCH || !result.v.pdispVal)
		return NULL;
	IDispatch* value = result.v.pdispVal;
	value->AddRef();
	return value;
}

HRESULT PutLong(IDispatch* object, const wchar_t* name, long value)
{
	VARIANT arg;
	VariantInit(&arg);
	arg.vt = VT_I4;
	arg.lVal = value;
	return DispatchInvoke(object, name, DISPATCH_PROPERTYPUT, NULL, &arg, 1);
}

HRESULT PutBool(IDispatch* object, const wchar_t* name, bool value)
{
	VARIANT arg;
	VariantInit(&arg);
	arg.vt = VT_BOOL;
	arg.boolVal = value ? VARIANT_TRUE : VARIANT_FALSE;
	return DispatchInvoke(object, name, DISPATCH_PROPERTYPUT, NULL, &arg, 1);
}

HRESULT Call(IDispatch* object, const wchar_t* name)
{
	Variant result;
	return DispatchInvoke(object, name, DISPATCH_METHOD, &result.v);
}

// Releases a COM object when it goes out of scope.
class Ref
{
public:
	explicit Ref(IDispatch* object) : p(object) {}
	~Ref() { if (p) p->Release(); }
	IDispatch* p;
private:
	Ref(const Ref&);
	Ref& operator=(const Ref&);
};

} // namespace

/*
** CEventHandler
**
** Constructor: connects to the event interface of iTunes.
**
*/
CPlayerITunes::CEventHandler::CEventHandler(CPlayerITunes* player) :
    m_RefCount(0),
    m_Player(player),
	m_ConnectionPoint(),
	m_ConnectionCookie(),
	m_EventIID(IID_NULL)
{
	for (int i = 0; i < EventCount; ++i)
		m_Dispids[i] = DISPID_UNKNOWN;

	IConnectionPointContainer* icpc = NULL;
	if (FAILED(m_Player->m_iTunes->QueryInterface(IID_IConnectionPointContainer, (void**)&icpc)) || !icpc)
		return;
	IEnumConnectionPoints* points = NULL;
	if (SUCCEEDED(icpc->EnumConnectionPoints(&points)) && points)
	{
		IConnectionPoint* point = NULL;
		while (!m_ConnectionPoint && points->Next(1, &point, NULL) == S_OK)
		{
			IID iid;
			if (SUCCEEDED(point->GetConnectionInterface(&iid)) && ResolveEvents(iid))
			{
				m_EventIID = iid;
				if (SUCCEEDED(point->Advise(this, &m_ConnectionCookie)))
				{
					m_ConnectionPoint = point;
					break;
				}
			}
			point->Release();
		}
		points->Release();
	}
	icpc->Release();
	if (!m_ConnectionPoint)
		qWarning() << "LH_NowPlaying: iTunes events unavailable, polling iTunes instead";
}

/*
** ResolveEvents
**
** Finds the dispatch IDs of the events in the type library of iTunes.
**
*/
bool CPlayerITunes::CEventHandler::ResolveEvents(const IID& iid)
{
	static const wchar_t* const names[EventCount] = {
		L"OnPlayerPlayEvent",
		L"OnPlayerStopEvent",
		L"OnPlayerPlayingTrackChangedEvent",
		L"OnSoundVolumeChangedEvent",
		L"OnAboutToPromptUserToQuitEvent"
	};

	ITypeInfo* info = NULL;
	if (FAILED(m_Player->m_iTunes->GetTypeInfo(0, LOCALE_USER_DEFAULT, &info)) || !info)
		return false;
	ITypeLib* library = NULL;
	UINT index = 0;
	HRESULT hr = info->GetContainingTypeLib(&library, &index);
	info->Release();
	if (FAILED(hr) || !library)
		return false;
	ITypeInfo* events = NULL;
	hr = library->GetTypeInfoOfGuid(iid, &events);
	library->Release();
	if (FAILED(hr) || !events)
		return false;

	bool found = false;
	for (int i = 0; i < EventCount; ++i)
	{
		LPOLESTR name = const_cast<LPOLESTR>(names[i]);
		if (SUCCEEDED(events->GetIDsOfNames(&name, 1, &m_Dispids[i])))
			found = true;
		else
			m_Dispids[i] = DISPID_UNKNOWN;
	}
	events->Release();
	return found;
}

/*
** ~CEventHandler
**
** Destructor.
**
*/
CPlayerITunes::CEventHandler::~CEventHandler()
{
	if (m_ConnectionPoint)
	{
		m_ConnectionPoint->Unadvise(m_ConnectionCookie);
		m_ConnectionPoint->Release();
	}
}

HRESULT STDMETHODCALLTYPE CPlayerITunes::CEventHandler::QueryInterface(REFIID iid, void** ppvObject)
{
	if (iid == IID_IUnknown || iid == IID_IDispatch || (iid == m_EventIID && iid != IID_NULL))
	{
		++m_RefCount;
		*ppvObject = this;
		return S_OK;
	}

	*ppvObject = NULL;
	return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE CPlayerITunes::CEventHandler::AddRef()
{
	return ++m_RefCount;
}

// The handler belongs to the player, which deletes it.
ULONG STDMETHODCALLTYPE CPlayerITunes::CEventHandler::Release()
{
	return --m_RefCount;
}

HRESULT STDMETHODCALLTYPE CPlayerITunes::CEventHandler::Invoke(DISPID dispidMember, REFIID, LCID, WORD, DISPPARAMS* dispParams, VARIANT*, EXCEPINFO*, UINT*)
{
	if (dispidMember == DISPID_UNKNOWN)
		return S_OK;

	if (dispidMember == m_Dispids[EventPlay])
	{
		m_Player->OnStateChange(true);
		m_Player->OnTrackChange();
	}
	else if (dispidMember == m_Dispids[EventStop])
	{
		m_Player->OnStateChange(false);
	}
	else if (dispidMember == m_Dispids[EventTrackChanged])
	{
		m_Player->OnTrackChange();
	}
	else if (dispidMember == m_Dispids[EventVolumeChanged])
	{
		if (dispParams && dispParams->cArgs >= 1)
		{
			Variant volume;
			if (SUCCEEDED(VariantCopyInd(&volume.v, &dispParams->rgvarg[0])) &&
				SUCCEEDED(VariantChangeType(&volume.v, &volume.v, 0, VT_I4)))
				m_Player->OnVolumeChange(volume.v.lVal);
		}
	}
	else if (dispidMember == m_Dispids[EventAboutToQuit])
	{
		// Let go of iTunes, so that it quits without asking about scripts.
		PostMessage(m_Player->m_CallbackWindow, WM_USER, TIMER_CHECKACTIVE, 0);
		SetTimer(m_Player->m_CallbackWindow, TIMER_CHECKACTIVE, 500, NULL);
	}

	return S_OK;
}

/*
** CPlayerITunes
**
** Constructor.
**
*/
CPlayerITunes::CPlayerITunes() : CPlayer(),
	m_CallbackWindow(),
	m_LastCheckTime(0),
	m_iTunesActive(false),
	m_iTunes(),
	m_iTunesEvent()
{
	// Create windows class
    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.hInstance = g_Instance;
	wc.lpfnWndProc = WndProc;
	wc.lpszClassName = L"NowPlayingITunesClass";
	RegisterClass(&wc);

	// Create callback window
	m_CallbackWindow = CreateWindow(L"NowPlayingITunesClass",
									L"CallbackWindow",
									WS_DISABLED,
									CW_USEDEFAULT,
									CW_USEDEFAULT,
									CW_USEDEFAULT,
									CW_USEDEFAULT,
									HWND_MESSAGE,
									NULL,
									g_Instance,
									this);
}

/*
** ~CPlayerITunes
**
** Destructor.
**
*/
CPlayerITunes::~CPlayerITunes()
{
	c_Player = NULL;

	DestroyWindow(m_CallbackWindow);
	UnregisterClass(L"NowPlayingITunesClass", g_Instance);

	Uninitialize();
}

/*
** Create
**
** Creates a shared class object.
**
*/
CPlayer* CPlayerITunes::Create()
{
	if (!c_Player)
	{
		c_Player = new CPlayerITunes();
	}

	return c_Player;
}

/*
** Initialize
**
** Connects to the running iTunes and to its events.
**
*/
void CPlayerITunes::Initialize()
{
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
	CLSID clsid;
	if (FAILED(CLSIDFromProgID(L"iTunes.Application", &clsid)))
	{
		qWarning() << "LH_NowPlaying: iTunes is not registered for automation";
		CoUninitialize();
		m_Initialized = false;
		return;
	}
	for (int attempt = 0; ; ++attempt)
	{
        HRESULT hr = CoCreateInstance(clsid, NULL, CLSCTX_LOCAL_SERVER, IID_IDispatch, (PVOID*)&m_iTunes);
        if (hr == CO_E_SERVER_EXEC_FAILURE && attempt < 20)
        {
            // This seems to happen if there is a modal dialog being shown in iTunes
            // or some other delay has occurred. Retrying should do the trick.
            qDebug() << "iTunes appears to be busy.";
            Sleep(100);
            continue;
        }
        else if (hr != S_OK)
        {
            qWarning() << "Failed to get hold of iTunes instance via COM (" << hr << ")";
            CoUninitialize();
            m_iTunes = NULL;
        }
        break;
	}

	if (m_iTunes)
	{
		m_Initialized = true;

		// Set up event handler
		m_iTunesEvent = new CEventHandler(this);

		// Try getting track info and player state
		long state;
		if (GetLong(m_iTunes, L"PlayerState", &state))
		{
			if (state == PlayerStateStopped)
			{
				// Determine if paused of stopped
				long position = 0;
				GetLong(m_iTunes, L"PlayerPosition", &position);

				if (position != 0)
				{
					m_State = PLAYER_PAUSED;
					OnTrackChange();
				}
			}
			else
			{
				m_State = PLAYER_PLAYING;
				OnTrackChange();
			}

			m_Volume = 0;
		}
	}
	else
	{
		m_Initialized = false;
	}
}

/*
** Uninitialize
**
** Close iTunes COM interface.
**
*/
void CPlayerITunes::Uninitialize()
{
	if (m_Initialized)
	{
		m_Initialized = false;
		ClearData();
		m_TrackKey.clear();

		delete m_iTunesEvent;
		m_iTunesEvent = NULL;
		m_iTunes->Release();
		m_iTunes = NULL;
        CoUninitialize();
	}
}

/*
** WndProc
**
** Window procedure for the callback window.
**
*/
LRESULT CALLBACK CPlayerITunes::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static CPlayerITunes* player;
	switch (msg)
	{
	case WM_CREATE:
		// Get pointer to the CPlayerITunes class from the CreateWindow call
		player = (CPlayerITunes*)(((CREATESTRUCT*)lParam)->lpCreateParams);
		return 0;

	case WM_USER:
		if (wParam == TIMER_CHECKACTIVE)
		{
			// Event handler calls this through a PostMessage when iTunes quits
			player->Uninitialize();
		}
		return 0;

	case WM_TIMER:
		if (wParam == TIMER_CHECKACTIVE)
		{
			if (!FindWindow(L"iTunesApp", L"iTunes") && !FindWindow(L"iTunes", L"iTunes"))
			{
				player->m_iTunesActive = false;
				KillTimer(hwnd, TIMER_CHECKACTIVE);
			}
		}
		return 0;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
}

/*
** CheckWindow
**
** Try to find iTunes periodically.
**
*/
bool CPlayerITunes::CheckWindow()
{
	DWORD time = GetTickCount();
	if (time - m_LastCheckTime > 5000)
	{
		m_LastCheckTime = time;

		if ((FindWindow(L"iTunesApp", L"iTunes") || FindWindow(L"iTunes", L"iTunes")) && !m_iTunesActive)
		{
                        m_iTunesActive = true;
			Initialize();
		}
	}

	return m_Initialized;
}

/*
** PollChanges
**
** Without events, reads the state and the track at each update.
**
*/
void CPlayerITunes::PollChanges()
{
	long state;
	if (GetLong(m_iTunes, L"PlayerState", &state))
		OnStateChange(state != PlayerStateStopped);

	std::wstring key;
	if (IDispatch* track = GetDispatch(m_iTunes, L"CurrentTrack"))
	{
		Ref release(track);
		key = GetString(track, L"Name") + L'\n' + GetString(track, L"Artist") + L'\n' +
			  GetString(track, L"Album") + L'\n' + GetString(track, L"Location");
	}
	if (key != m_TrackKey)
	{
		m_TrackKey = key;
		OnTrackChange();
	}
}

/*
** UpdateData
**
** Called during each update of the main measure.
**
*/
void CPlayerITunes::UpdateData()
{
	if (!m_Initialized && !CheckWindow())
		return;
	if (!m_iTunesEvent || !m_iTunesEvent->IsConnected())
		PollChanges();
	if (m_State != PLAYER_STOPPED)
	{
		long position;
		if (GetLong(m_iTunes, L"PlayerPosition", &position))
			m_Position = (UINT)position;
	}
}

/*
** OnTrackChange
**
** Called by iTunes event handler on track change.
**
*/
void CPlayerITunes::OnTrackChange()
{
	IDispatch* track = GetDispatch(m_iTunes, L"CurrentTrack");
	if (!track)
	{
		ClearData();
		return;
	}
	Ref releaseTrack(track);

	// Get metadata
	m_Artist = GetString(track, L"Artist");
	m_Title = GetString(track, L"Name");
	m_Album = GetString(track, L"Album");

	long value;
	m_Duration = GetLong(track, L"Duration", &value) ? (UINT)value : 0;

	// Rating is 0 - 100, divide to 0 - 5
	m_Rating = GetLong(track, L"Rating", &value) ? (UINT)(value / 20L) : 0;

	if (IDispatch* playlist = GetDispatch(track, L"Playlist"))
	{
		Ref releasePlaylist(playlist);
		bool shuffle;
		if (GetBool(playlist, L"Shuffle", &shuffle))
			m_Shuffle = shuffle;
		long repeat;
		if (GetLong(playlist, L"SongRepeat", &repeat))
			m_Repeat = repeat != 0;
	}

	// Only file and CD tracks have a location.
	const std::wstring location = GetString(track, L"Location");
	if (location.empty() || location == m_FilePath)
		return;
	++m_TrackCount;
	m_FilePath = location;

	if ((m_Measures & MEASURE_COVER) && !CachedArtworkValid())
	{
		m_CoverPath.clear();

		// Check for embedded art through iTunes interface
		IDispatch* artworks = GetDispatch(track, L"Artwork");
		Ref releaseArtworks(artworks);
		long count = 0;
		if (artworks && GetLong(artworks, L"Count", &count) && count > 0)
		{
			VARIANT first;
			VariantInit(&first);
			first.vt = VT_I4;
			first.lVal = 1;
			if (IDispatch* artwork = GetDispatch(artworks, L"Item", &first, 1))
			{
				Ref releaseArtwork(artwork);
				QString extension = "jpg";
				long format;
				if (GetLong(artwork, L"Format", &format) &&
					(format == ArtworkFormatPNG || format == ArtworkFormatBMP))
					extension = "png";
				#ifdef iTunes_debug
					qDebug() << "iTunes: artwork: format is " << extension;
				#endif

				if(QFile::exists(m_artworkCache->cacheFile))
					QFile::remove(m_artworkCache->cacheFile);
				UpdateCachedArtwork( QString("%0%1art.%2")
						.arg(m_artworkCache->cachePath)
						.arg(m_artworkCache->cachePath.endsWith("/")? "" : "/")
						.arg(extension) );

				VARIANT path;
				VariantInit(&path);
				path.vt = VT_BSTR;
				path.bstrVal = ::SysAllocString((const OLECHAR*)(m_artworkCache->cacheFile.replace("/","\\")).utf16());
				Variant result;
				if (SUCCEEDED(DispatchInvoke(artwork, L"SaveArtworkToFile", DISPATCH_METHOD, &result.v, &path, 1)))
					m_CoverPath = m_artworkCache->cacheFile.toStdWString();
				VariantClear(&path);
			}
		}
	}

	if (m_Measures & MEASURE_LYRICS)
	{
		FindLyrics();
	}
}

/*
** OnStateChange
**
** Called by iTunes event handler on player state change.
**
*/
void CPlayerITunes::OnStateChange(bool playing)
{
	if (playing)
	{
		m_State = PLAYER_PLAYING;
	}
	else
	{
		// Guess if paused or stopped from track time
		m_State = (m_Position == 0) ? PLAYER_STOPPED : PLAYER_PAUSED;
	}
}

/*
** OnVolumeChange
**
** Called by iTunes event handler on volume change.
**
*/
void CPlayerITunes::OnVolumeChange(int volume)
{
	m_Volume = volume;
}

/*
** Pause
**
** Handles the Pause bang.
**
*/
void CPlayerITunes::Pause()
{
	Call(m_iTunes, L"Pause");
}

/*
** Play
**
** Handles the Play bang.
**
*/
void CPlayerITunes::Play()
{
	Call(m_iTunes, L"Play");
}

/*
** Stop
**
** Handles the Stop bang.
**
*/
void CPlayerITunes::Stop()
{
	Call(m_iTunes, L"Stop");
}

/*
** Next
**
** Handles the Next bang.
**
*/
void CPlayerITunes::Next()
{
	Call(m_iTunes, L"NextTrack");
}

/*
** Previous
**
** Handles the Previous bang.
**
*/
void CPlayerITunes::Previous()
{
	Call(m_iTunes, L"PreviousTrack");
}

/*
** SetPosition
**
** Handles the SetPosition bang.
**
*/
void CPlayerITunes::SetPosition(int position)
{
	PutLong(m_iTunes, L"PlayerPosition", (long)position);
}

/*
** SetRating
**
** Handles the SetRating bang.
**
*/
void CPlayerITunes::SetRating(int rating)
{
	if (IDispatch* track = GetDispatch(m_iTunes, L"CurrentTrack"))
	{
		Ref release(track);
		PutLong(track, L"Rating", (long)(rating * 20));
	}
}

/*
** SetVolume
**
** Handles the SetVolume bang.
**
*/
void CPlayerITunes::SetVolume(int volume)
{
	PutLong(m_iTunes, L"SoundVolume", (long)volume);
}

/*
** SetShuffle
**
** Handles the SetShuffle bang.
**
*/
void CPlayerITunes::SetShuffle(bool state)
{
	if (IDispatch* track = GetDispatch(m_iTunes, L"CurrentTrack"))
	{
		Ref releaseTrack(track);
		if (IDispatch* playlist = GetDispatch(track, L"Playlist"))
		{
			Ref releasePlaylist(playlist);
			m_Shuffle = state;
			PutBool(playlist, L"Shuffle", m_Shuffle);
		}
	}
}

/*
** SetRepeat
**
** Handles the SetRepeat bang.
**
*/
void CPlayerITunes::SetRepeat(bool state)
{
	if (IDispatch* track = GetDispatch(m_iTunes, L"CurrentTrack"))
	{
		Ref releaseTrack(track);
		if (IDispatch* playlist = GetDispatch(track, L"Playlist"))
		{
			Ref releasePlaylist(playlist);
			m_Repeat = state;
			PutLong(playlist, L"SongRepeat", m_Repeat ? 1 : 0);   // 1: repeat the song
		}
	}
}

/*
** ClosePlayer
**
** Handles the ClosePlayer bang.
**
*/
void CPlayerITunes::ClosePlayer()
{
	Call(m_iTunes, L"Quit");
	Uninitialize();
	SetTimer(m_CallbackWindow, TIMER_CHECKACTIVE, 500, NULL);
}

/*
** OpenPlayer
**
** Handles the OpenPlayer bang.
**
*/
void CPlayerITunes::OpenPlayer(std::wstring& path)
{
	ShellExecute(NULL, L"open", path.empty() ? L"iTunes.exe" : path.c_str(), NULL, NULL, SW_SHOW);
}
