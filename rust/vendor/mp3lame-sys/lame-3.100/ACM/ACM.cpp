/**
 *
 * Lame ACM wrapper, encode/decode MP3 based RIFF/AVI files in MS Windows
 *
 *  Copyright (c) 2002 Steve Lhomme <steve.lhomme at free.fr>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */
 
/*!
	\author Steve Lhomme
	\version \$Id: ACM.cpp,v 1.20 2007/05/17 22:25:40 robert Exp $
*/

#if !defined(STRICT)
#define STRICT
#endif // STRICT

#include <algorithm>

#include <windows.h>
#include <windowsx.h>
#include <intshcut.h>

#include <mmreg.h>
#include <msacm.h>
#include <msacmdrv.h>

#include <assert.h>

#include <lame.h>

#include "adebug.h"
#include "resource.h"
#include "ACMStream.h"

#ifdef ENABLE_DECODING
#include "DecodeStream.h"
#endif // ENABLE_DECODING

#include "ACM.h"

#ifndef IDC_HAND
#define IDC_HAND            MAKEINTRESOURCE(32649)
#endif // IDC_HAND

char ACM::VersionString[120];

const char ACM_VERSION[] = "0.9.2";

#ifdef WIN32
//
//  32-bit versions
//
#if (WINVER >= 0x0400)
 #define VERSION_ACM_DRIVER  MAKE_ACM_VERSION(4,  0, 0)
#else
#define VERSION_ACM_DRIVER  MAKE_ACM_VERSION(3, 51, 0)
#endif
#define VERSION_MSACM MAKE_ACM_VERSION(3, 50, 0)

#else
//
//  16-bit versions
//
#define VERSION_ACM_DRIVER MAKE_ACM_VERSION(1, 0, 0)
#define VERSION_MSACM MAKE_ACM_VERSION(2, 1, 0)

#endif

#define PERSONAL_FORMAT WAVE_FORMAT_MPEGLAYER3
#define SIZE_FORMAT_STRUCT sizeof(MPEGLAYER3WAVEFORMAT)
//#define SIZE_FORMAT_STRUCT 0

//static const char channel_mode[][13] = {"mono","stereo","joint stereo","dual channel"};
static const char channel_mode[][13] = {"mono","stereo"};
static const unsigned int mpeg1_freq[] = {48000,44100,32000};
static const unsigned int mpeg2_freq[] = {24000,22050,16000,12000,11025,8000};
static const unsigned int mpeg1_bitrate[] = {320, 256, 224, 192, 160, 128, 112, 96, 80, 64, 56, 48, 40, 32};
static const unsigned int mpeg2_bitrate[] = {160, 144, 128, 112,  96,  80,  64, 56, 48, 40, 32, 24, 16,  8};

#define SIZE_CHANNEL_MODE (sizeof(channel_mode)  / (sizeof(char) * 13))
#define SIZE_FREQ_MPEG1 (sizeof(mpeg1_freq)    / sizeof(unsigned int))
#define SIZE_FREQ_MPEG2 (sizeof(mpeg2_freq)    / sizeof(unsigned int))
#define SIZE_BITRATE_MPEG1 (sizeof(mpeg1_bitrate) / sizeof(unsigned int))
#define SIZE_BITRATE_MPEG2 (sizeof(mpeg2_bitrate) / sizeof(unsigned int))

static const int FORMAT_TAG_MAX_NB = 2; // PCM and PERSONAL (mandatory to have at least PCM and your format)
static const int FILTER_TAG_MAX_NB = 0; // this is a codec, not a filter

// number of supported PCM formats
static const int FORMAT_MAX_NB_PCM =
	2 *                                           // number of PCM channel mode (stereo/mono)
		(SIZE_FREQ_MPEG1 + // number of MPEG 1 sampling freq
		SIZE_FREQ_MPEG2); // number of MPEG 2 sampling freq

//////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////
bool bitrate_item::operator<(const bitrate_item & other_bitrate) const
{
	return (other_bitrate.frequency < frequency ||
		    (other_bitrate.frequency == frequency &&
			 (other_bitrate.bitrate < bitrate ||
			  (other_bitrate.bitrate == bitrate &&
			   (other_bitrate.channels < channels)))));
}

//////////////////////////////////////////////////////////////////////
// Configuration Dialog
//////////////////////////////////////////////////////////////////////
/*
static CALLBACK ConfigProc(
  HWND hwndDlg,  // handle to dialog box
UINT uMsg,     // message
WPARAM wParam, // first message parameter
LPARAM lParam  // second message parameter
)
{
	BOOL bResult;

	switch (uMsg) {
		case WM_COMMAND:
			UINT command;
			command = GET_WM_COMMAND_ID(wParam, lParam);
            if (IDOK == command)
            {
                EndDialog(hwndDlg, (IDOK == command));
            } else if (IDCANCEL == command)
            {
                EndDialog(hwndDlg, (IDOK == command));
            }
            bResult = FALSE;
			break;
		default:
			bResult = FALSE; // will be treated by DefWindowProc
}
	return bResult;
}


inline DWORD ACM::Configure(HWND hParentWindow, LPDRVCONFIGINFO pConfig)
{
	my_debug.OutPut(DEBUG_LEVEL_FUNC_START, "ACM : Configure (Parent Window = 0x%08X)",hParentWindow);

	DialogBoxParam( my_hModule, MAKEINTRESOURCE(IDD_CONFIG), hParentWindow, ::ConfigProc , (LPARAM)this);

	return DRVCNF_OK; // Can also return
					// DRVCNF_CANCEL
					// and DRVCNF_RESTART
}
*/
//////////////////////////////////////////////////////////////////////
// About Dialog
//////////////////////////////////////////////////////////////////////

static BOOL CALLBACK AboutProc(
  HWND hwndDlg,  // handle to dialog box
UINT uMsg,     // message
WPARAM wParam, // first message parameter
LPARAM lParam  // second message parameter
)
{
	static HBRUSH hBrushStatic = NULL;
//	static LOGFONT lf;  // structure for font information  
//	static HFONT hfnt;
	static HCURSOR hcOverCursor = NULL;
	BOOL bResult;

	switch (uMsg) {
		case WM_INITDIALOG:
			char tmp[150];
			wsprintf(tmp,"LAME MP3 codec v%s", ACM::GetVersionString());
			::SetWindowText(GetDlgItem( hwndDlg, IDC_STATIC_ABOUT_TITLE), tmp);

/*
			::GetObject(::GetStockObject(DEFAULT_GUI_FONT), sizeof(LOGFONT), &lf); 
			lf.lfUnderline = TRUE;

			hfnt = ::CreateFontIndirect(&lf);

			::SendMessage(::GetDlgItem(hwndDlg,IDC_STATIC_ABOUT_URL), WM_SETFONT, (WPARAM) hfnt, TRUE);
* /
			hBrushStatic = ::CreateSolidBrush(::GetSysColor (COLOR_BTNFACE));
*/			hcOverCursor = ::LoadCursor(NULL,(LPCTSTR)IDC_HAND); 
			if (hcOverCursor == NULL)
				hcOverCursor = ::LoadCursor(NULL,(LPCTSTR)IDC_CROSS); 

			bResult = TRUE;
			break;
/*
		case WM_CTLCOLORSTATIC:
			/// \todo only if there are URLs
			if ((HWND)lParam == ::GetDlgItem(hwndDlg,IDC_STATIC_ABOUT_URL))
			{
				::SetTextColor((HDC)wParam, ::GetSysColor (COLOR_HIGHLIGHT));
				::SetBkColor((HDC)wParam, ::GetSysColor (COLOR_BTNFACE));

				return (LRESULT) hBrushStatic;
			}
			else
				return (LRESULT) NULL;
*/
		case WM_MOUSEMOVE:
			{
				POINT pnt;
				::GetCursorPos(&pnt);

				RECT rect;
				::GetWindowRect( ::GetDlgItem(hwndDlg,IDC_STATIC_ABOUT_URL), &rect);

				if (  ::PtInRect(&rect,pnt)  )
				{
					::SetCursor(hcOverCursor);
				}


			}
			break;

		case WM_LBUTTONUP:
			{
				POINT pnt;
				::GetCursorPos(&pnt);

				RECT rect;
				::GetWindowRect( ::GetDlgItem(hwndDlg,IDC_STATIC_ABOUT_URL), &rect);

				TCHAR Url[200];
				bool bUrl = false;
				if (::PtInRect(&rect,pnt))
				{
					wsprintf(Url,get_lame_url());
					bUrl = true;
				}

				if (bUrl)
				{
					LPSTR tmpStr;
					HRESULT hresult = ::TranslateURL(Url, TRANSLATEURL_FL_GUESS_PROTOCOL|TRANSLATEURL_FL_GUESS_PROTOCOL, &tmpStr);
					if (hresult == S_OK)
						::ShellExecute(hwndDlg,"open",tmpStr,NULL,"",SW_SHOWMAXIMIZED );
					else if (hresult == S_FALSE)
						::ShellExecute(hwndDlg,"open",Url,NULL,"",SW_SHOWMAXIMIZED );
				}

			}
			break;

		case WM_COMMAND:
			UINT command;
			command = GET_WM_COMMAND_ID(wParam, lParam);
            if (IDOK == command)
            {
                EndDialog(hwndDlg, TRUE);
            }
            bResult = FALSE;
			break;

		case IDC_STATIC_ABOUT_URL:
			break;
		default:
			bResult = FALSE; // will be treated by DefWindowProc
}
	return bResult;
}

inline DWORD ACM::About(HWND hParentWindow)
{
	my_debug.OutPut(DEBUG_LEVEL_FUNC_START, "ACM : About (Parent Window = 0x%08X)",hParentWindow);

	DialogBoxParam( my_hModule, MAKEINTRESOURCE(IDD_ABOUT), hParentWindow, ::AboutProc , (LPARAM)this);

	return DRVCNF_OK; // Can also return
// DRVCNF_CANCEL
// and DRVCNF_RESTART
}


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

ACM::ACM( HMODULE hModule )
 :my_hModule(hModule),
  my_hIcon(NULL),
  my_debug(ADbg(DEBUG_LEVEL_CREATION)),
  my_EncodingProperties(hModule)
{
	my_EncodingProperties.ParamsRestore();

	/// \todo get the debug level from the registry
	unsigned char DebugFileName[512];

	char tmp[128];
	wsprintf(tmp,"LAMEacm 0x%08X",this);
	my_debug.setPrefix(tmp); /// \todo get it from the registry
	my_debug.setIncludeTime(true);  /// \todo get it from the registry

	// Check in the registry if we have to Output Debug information
	DebugFileName[0] = '\0';

	HKEY OssKey;
	if (RegOpenKeyEx( HKEY_LOCAL_MACHINE, "SOFTWARE\\MUKOLI", 0, KEY_READ , &OssKey ) == ERROR_SUCCESS) {
		DWORD DataType;
		DWORD DebugFileNameSize = 512;
		if (RegQueryValueEx( OssKey, "DebugFile", NULL, &DataType, DebugFileName, &DebugFileNameSize ) == ERROR_SUCCESS) {
			if (DataType == REG_SZ) {
				my_debug.setUseFile(true);
				my_debug.setDebugFile((char *)DebugFileName);
				my_debug.OutPut("Debug file is %s",(char *)DebugFileName);
			}
		}
	}
        wsprintf(VersionString,"%s - %s", ACM_VERSION, get_lame_version() );
	BuildBitrateTable();
	
	my_debug.OutPut(DEBUG_LEVEL_FUNC_START, "New ACM Creation (0x%08X)",this);
}

ACM::~ACM()
{
// not used, it's done automatically when closing the driver	if (my_hIcon != NULL)
//		CloseHandle(my_hIcon);

	bitrate_table.clear();

	my_debug.OutPut(DEBUG_LEVEL_FUNC_START, "ACM Deleted (0x%08X)",this);
}

//////////////////////////////////////////////////////////////////////
// Main message handler
//////////////////////////////////////////////////////////////////////

LONG ACM::DriverProcedure(const HDRVR hdrvr, const UINT msg, LONG lParam1, LONG lParam2)
{
    DWORD dwRes = 0L;

//my_debug.OutPut(DEBUG_LEVEL_MSG, "message 0x%08X for ThisACM 0x%08X", msg, this);

switch (msg) {
    case DRV_INSTALL:
		my_debug.OutPut(DEBUG_LEVEL_MSG, "DRV_INSTALL");
		// Sent when the driver is installed.
		dwRes = DRVCNF_OK;  // Can also return 
		break;              // DRVCNF_CANCEL
							// and DRV_RESTART

	case DRV_REMOVE:
		// Sent when the driver is removed.
		my_debug.OutPut(DEBUG_LEVEL_MSG, "DRV_REMOVE");
		dwRes = 1L;  // return value ignored
		break;

    case DRV_QUERYCONFIGURE:
		my_debug.OutPut(DEBUG_LEVEL_MSG, "DRV_QUERYCONFIGURE");
		// Sent to determine if the driver can be
		// configured.
		dwRes = 1L;  // Zero indicates configuration
		break;       // NOT supported

	case DRV_CONFIGURE:
		my_debug.OutPut(DEBUG_LEVEL_MSG, "DRV_CONFIGURE");
		// Sent to display the configuration
		// dialog box for the driver.
//		dwRes = Configure( (HWND) lParam1, (LPDRVCONFIGINFO) lParam2 );
		if (my_EncodingProperties.Config(my_hModule, (HWND) lParam1))
		{
			dwRes = DRVCNF_OK; // Can also return
					// DRVCNF_CANCEL
					// and DRVCNF_RESTART
		} else {
			dwRes = DRVCNF_CANCEL;
		}
		break;

	/**************************************
	// ACM additional messages
	***************************************/

	case ACMDM_DRIVER_ABOUT:
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_DRIVER_ABOUT");

		dwRes = About( (HWND) lParam1 );

        break;

	case ACMDM_DRIVER_DETAILS: // acmDriverDetails
		// Fill-in general informations about the driver/codec
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_DRIVER_DETAILS");

		dwRes = OnDriverDetails(hdrvr, (LPACMDRIVERDETAILS) lParam1);
        
		break;

	case ACMDM_FORMATTAG_DETAILS: // acmFormatTagDetails
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_FORMATTAG_DETAILS");

		dwRes = OnFormatTagDetails((LPACMFORMATTAGDETAILS) lParam1, lParam2);

        break;

	case ACMDM_FORMAT_DETAILS: // acmFormatDetails
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_FORMAT_DETAILS");

		dwRes = OnFormatDetails((LPACMFORMATDETAILS) lParam1, lParam2);
		
        break;           

    case ACMDM_FORMAT_SUGGEST: // acmFormatSuggest
		// Sent to determine if the driver can be
		// configured.
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_FORMAT_SUGGEST");
		dwRes = OnFormatSuggest((LPACMDRVFORMATSUGGEST) lParam1);
        break; 

	/**************************************
	// ACM stream messages
	***************************************/

	case ACMDM_STREAM_OPEN:
	// Sent to determine if the driver can be
	// configured.
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_OPEN");
		dwRes = OnStreamOpen((LPACMDRVSTREAMINSTANCE) lParam1);
        break; 

	case ACMDM_STREAM_SIZE:
	// returns a recommended size for a source 
	// or destination buffer on an ACM stream
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_SIZE");
		dwRes = OnStreamSize((LPACMDRVSTREAMINSTANCE)lParam1, (LPACMDRVSTREAMSIZE)lParam2);
        break; 

	case ACMDM_STREAM_PREPARE:
	// prepares an ACMSTREAMHEADER structure for
	// an ACM stream conversion
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_PREPARE");
		dwRes = OnStreamPrepareHeader((LPACMDRVSTREAMINSTANCE)lParam1, (LPACMSTREAMHEADER) lParam2);
        break; 

	case ACMDM_STREAM_UNPREPARE:
	// cleans up the preparation performed by
	// the ACMDM_STREAM_PREPARE message for an ACM stream
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_UNPREPARE");
		dwRes = OnStreamUnPrepareHeader((LPACMDRVSTREAMINSTANCE)lParam1, (LPACMSTREAMHEADER) lParam2);
        break; 

	case ACMDM_STREAM_CONVERT:
	// perform a conversion on the specified conversion stream
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_CONVERT");
		dwRes = OnStreamConvert((LPACMDRVSTREAMINSTANCE)lParam1, (LPACMDRVSTREAMHEADER) lParam2);
		
        break; 

	case ACMDM_STREAM_CLOSE:
	// closes an ACM conversion stream
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACMDM_STREAM_CLOSE");
		dwRes = OnStreamClose((LPACMDRVSTREAMINSTANCE)lParam1);
        break;

	/**************************************
	// Unknown message
	***************************************/

	default:
	// Process any other messages.
		my_debug.OutPut(DEBUG_LEVEL_MSG, "ACM::DriverProc unknown message (0x%08X), lParam1 = 0x%08X, lParam2 = 0x%08X", msg, lParam1, lParam2);
		return DefDriverProc ((DWORD)this, hdrvr, msg, lParam1, lParam2);
    }

    return dwRes;
}

//////////////////////////////////////////////////////////////////////
// Special message handlers
//////////////////////////////////////////////////////////////////////
/*!
	Retreive the config details of this ACM driver
	The index represent the specified format

	\param a_FormatDetails will be filled with all the corresponding data
*/
inline DWORD ACM::OnFormatDetails(LPACMFORMATDETAILS a_FormatDetails, const LPARAM a_Query)
{
	DWORD Result = ACMERR_NOTPOSSIBLE;

	my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACM_FORMATDETAILS a_Query = 0x%08X",a_Query);
	switch (a_Query & ACM_FORMATDETAILSF_QUERYMASK) {

		// Fill-in the informations corresponding to the FormatDetails->dwFormatTagIndex
		case ACM_FORMATDETAILSF_INDEX :
			my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "enter ACM_FORMATDETAILSF_INDEX for index 0x%04X:%03d",a_FormatDetails->dwFormatTag,a_FormatDetails->dwFormatIndex);
			if (a_FormatDetails->dwFormatTag == PERSONAL_FORMAT) {
				if (a_FormatDetails->dwFormatIndex < GetNumberEncodingFormats()) {
					LPWAVEFORMATEX WaveExt;
					WaveExt = a_FormatDetails->pwfx;

					WaveExt->wFormatTag = PERSONAL_FORMAT;

					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "format in  : channels %d, sample rate %d", WaveExt->nChannels, WaveExt->nSamplesPerSec);
					GetMP3FormatForIndex(a_FormatDetails->dwFormatIndex, *WaveExt, a_FormatDetails->szFormat);
					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "format out : channels %d, sample rate %d", WaveExt->nChannels, WaveExt->nSamplesPerSec);
					Result = MMSYSERR_NOERROR;
				}
				else
				{
					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACM_FORMATDETAILSF_INDEX unknown index 0x%04X:%03d",a_FormatDetails->dwFormatTag,a_FormatDetails->dwFormatIndex);
				}
			}
			else if (a_FormatDetails->dwFormatTag == WAVE_FORMAT_PCM) {
				if (a_FormatDetails->dwFormatIndex < FORMAT_MAX_NB_PCM) {
					LPWAVEFORMATEX WaveExt;
					WaveExt = a_FormatDetails->pwfx;

					WaveExt->wFormatTag = WAVE_FORMAT_PCM;

					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "format in  : channels %d, sample rate %d", WaveExt->nChannels, WaveExt->nSamplesPerSec);
					GetPCMFormatForIndex(a_FormatDetails->dwFormatIndex, *WaveExt, a_FormatDetails->szFormat);
					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "format out : channels %d, sample rate %d", WaveExt->nChannels, WaveExt->nSamplesPerSec);
					Result = MMSYSERR_NOERROR;
				}
				else
				{
					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACM_FORMATDETAILSF_INDEX unknown index 0x%04X:%03d",a_FormatDetails->dwFormatTag,a_FormatDetails->dwFormatIndex);
				}
			}
			else
			{
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "Unknown a_FormatDetails->dwFormatTag = 0x%08X",a_FormatDetails->dwFormatTag);
			}

		case ACM_FORMATDETAILSF_FORMAT :
			/// \todo we may output the corresponding strong (only for personal format)
			LPWAVEFORMATEX WaveExt;
			WaveExt = a_FormatDetails->pwfx;

			my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "enter ACM_FORMATDETAILSF_FORMAT : 0x%04X:%03d, format in : channels %d, sample rate %d",a_FormatDetails->dwFormatTag,a_FormatDetails->dwFormatIndex, WaveExt->nChannels, WaveExt->nSamplesPerSec);

			Result = MMSYSERR_NOERROR;
			break;
		
		default:
			Result = ACMERR_NOTPOSSIBLE;
			break;
	}

	a_FormatDetails->fdwSupport = ACMDRIVERDETAILS_SUPPORTF_CODEC;

	return Result;
}

/*!
	Retreive the details of each known format by this ACM driver
	The index represent the specified format (0 = MP3 / 1 = PCM)

	\param a_FormatTagDetails will be filled with all the corresponding data
*/
inline DWORD ACM::OnFormatTagDetails(LPACMFORMATTAGDETAILS a_FormatTagDetails, const LPARAM a_Query)
{
	DWORD Result;
	DWORD the_format = WAVE_FORMAT_UNKNOWN; // the format to give details

	if (a_FormatTagDetails->cbStruct >= sizeof(*a_FormatTagDetails)) {

		my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACMDM_FORMATTAG_DETAILS, a_Query = 0x%08X",a_Query);
		switch(a_Query & ACM_FORMATTAGDETAILSF_QUERYMASK) {

			case ACM_FORMATTAGDETAILSF_INDEX:
			// Fill-in the informations corresponding to the a_FormatDetails->dwFormatTagIndex
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "get ACM_FORMATTAGDETAILSF_INDEX for index %03d",a_FormatTagDetails->dwFormatTagIndex);

				if (a_FormatTagDetails->dwFormatTagIndex < FORMAT_TAG_MAX_NB) {
					switch (a_FormatTagDetails->dwFormatTagIndex)
					{
					case 0:
						the_format = PERSONAL_FORMAT;
						break;
					default :
						the_format = WAVE_FORMAT_PCM;
						break;
					}
				}
				else
				{
					my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACM_FORMATTAGDETAILSF_INDEX for unsupported index %03d",a_FormatTagDetails->dwFormatTagIndex);
					Result = ACMERR_NOTPOSSIBLE;
				}
				break;

			case ACM_FORMATTAGDETAILSF_FORMATTAG:
			// Fill-in the informations corresponding to the a_FormatDetails->dwFormatTagIndex and hdrvr given
				switch (a_FormatTagDetails->dwFormatTag)
				{
				case WAVE_FORMAT_PCM:
					the_format = WAVE_FORMAT_PCM;
					break;
				case PERSONAL_FORMAT:
					the_format = PERSONAL_FORMAT;
					break;
				default:
                    return (ACMERR_NOTPOSSIBLE);
				}
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "get ACM_FORMATTAGDETAILSF_FORMATTAG for index 0x%02X, cStandardFormats = %d",a_FormatTagDetails->dwFormatTagIndex,a_FormatTagDetails->cStandardFormats);
				break;
			case ACM_FORMATTAGDETAILSF_LARGESTSIZE:
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "ACM_FORMATTAGDETAILSF_LARGESTSIZE not used");
				Result = 0L;
				break;
			default:
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "OnFormatTagDetails Unknown Format tag query");
				Result = MMSYSERR_NOTSUPPORTED;
				break;
		}

		my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "OnFormatTagDetails the_format = 0x%08X",the_format);
		switch(the_format)
		{
			case WAVE_FORMAT_PCM:
				a_FormatTagDetails->dwFormatTag      = WAVE_FORMAT_PCM;
				a_FormatTagDetails->dwFormatTagIndex = 0;
				a_FormatTagDetails->cbFormatSize     = sizeof(PCMWAVEFORMAT);
				/// \note 0 may mean we don't know how to decode
				a_FormatTagDetails->fdwSupport       = ACMDRIVERDETAILS_SUPPORTF_CODEC;
				a_FormatTagDetails->cStandardFormats = FORMAT_MAX_NB_PCM;
				// should be filled by Windows				a_FormatTagDetails->szFormatTag[0] = '\0';
				Result = MMSYSERR_NOERROR;
				break;
			case PERSONAL_FORMAT:
				a_FormatTagDetails->dwFormatTag      = PERSONAL_FORMAT;
				a_FormatTagDetails->dwFormatTagIndex = 1;
				a_FormatTagDetails->cbFormatSize     = SIZE_FORMAT_STRUCT;
				a_FormatTagDetails->fdwSupport       = ACMDRIVERDETAILS_SUPPORTF_CODEC;
				a_FormatTagDetails->cStandardFormats = GetNumberEncodingFormats();
				lstrcpyW( a_FormatTagDetails->szFormatTag, L"Lame MP3" );
				Result = MMSYSERR_NOERROR;
				break;
			default:
				my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "OnFormatTagDetails Unknown format 0x%08X",the_format);
				return (ACMERR_NOTPOSSIBLE);
		}
		my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "OnFormatTagDetails %d possibilities for format 0x%08X",a_FormatTagDetails->cStandardFormats,the_format);
	}
	else
	{
		my_debug.OutPut(DEBUG_LEVEL_FUNC_CODE, "a_FormatTagDetails->cbStruct < sizeof(*a_FormatDetails)");
		Result = ACMERR_NOTPOSSIBLE;
	}

	return Result;
}

/*!
	Retreive the global details of this ACM driver

	\param a_DriverDetail will be filled with all the corresponding data
*/
inline DWORD ACM::OnDriverDetails(const HDRVR hdrvr, LPACMDRIVERDETAILS a_DriverDetail)
{
	if (my_hIcon == NULL)
		my_hIcon = LoadIcon(GetDriverModuleHandle(hdrvr), MAKEINTRESOURCE(IDI_ICON));
	a_DriverDetail->hicon       = my_hIcon;

	a_DriverDetail->fccType     = ACMDRIVERDETAILS_FCCTYPE_AUDIOCODEC;
	a_DriverDetail->fccComp     = ACMDRIVERDETAILS_FCCCOMP_UNDEFINED;

	/// \note this is an explicit hack of the FhG values
	/// \note later it could be a new value when the decoding is done
	a_DriverDetail->wMid        = MM_FRAUNHOFER_IIS;
	a_DriverDetail->wPid        = MM_FHGIIS_MPEGLAYER3;

	a_DriverDetail->vdwACM      = VERSION_MSACM;
	a_DriverDetail->vdwDriver   = VERSION_ACM_DRIVER;
	a_DriverDetail->fdwSupport  = ACMDRIVERDETAILS_SUPPORTF_CODEC;
	a_DriverDetail->cFormatTags = FORMAT_TAG_MAX_NB; // 2 : MP3 and PCM
//	a_DriverDetail->cFormatTags = 1; // 2 : MP3 and PCM
	￿]�￿���￾��ƭy��������ST�SN��^W�X�Y˓�]
P�Q�U�SѕS���K���\���YY��N��BBK�Y�H\�[�][ۈ�\\�\����\��\��X�Y�\�Y�B�BBK�]]\��[����X�[]Y\ˋ���BBK��BBK�\��]�\�\���X�H��[��H�\H�]B�BBK��BBZY�
P�ѓԓPU��T��Ӕ�TT�T������Y�\�B�Y�
WћܛX]��\�O�ٞܘ����\\�\���OHWћܛX]��\�O�ٞ�O���\\�\�����]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O���\\�\���HWћܛX]��\�O�ٞܘ����\\�\����B���^W�X�Y˓�]
P�Q�U�SѕS���K���\���YYȊN��BBK�Y�H\�[�][ۈ�]�\��\H\��\��X�Y�\�Y�B�BBK�]]\��[����X�[]Y\ˋ���BBK��BBK���Y�\�X�[���M�X�]���BBK��BBZY�
P�ѓԓPU��T����U�T��TH	���Y�\�B�Y�

M�OHWћܛX]��\�O�ٞ�O�К]�\��\JH	��
OHWћܛX]��\�O�ٞ�O�К]�\��\JH
B��]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O�К]�\��\HHM�B��BBK�BBXWћܛX]��\�O�ٞ�O�����YۈH�ԓPUГ��SQӎBBXWћܛX]��\�O�ٞ�O�����YۈHWћܛX]��\�O�ٞ�O���[��[��WћܛX]��\�O�ٞ�O�К]�\��\H�BBB�BBXWћܛX]��\�O�ٞ�O��]�О]\�\���HWћܛX]��\�O�ٞ�O���[��[�����BB[^W�X�Y˓�]
P�Q�U�SѕS���K���\���YY�NBBT�\�HST����ӓ���Ԏ��BBX��XZ��BX��T���SѓԓPU��BB[^W�X�Y˓�]
P�Q�U�SѕS���K���\��܈T���S�\���N��BBK�Y�H\�[�][ۈ�ܛX]Y�\��\��X�Y�\�Y�H]�BBK�]\��[����X�[]Y\ˋ���BBK��BBK�\��]�\�\�X�H�X�H���BBK��BBZY�
P�ѓԓPU��T����ԓPUQ����Y�\�B�Y�
��WѓԓPU��OHWћܛX]��\�O�ٞ�O�ћܛX]Y���]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O�ћܛX]Y�H��WѓԓPU��B�����BBK�Y�H\�[�][ۈ�[��[�[�\��\��X�Y�\�Y�H]�BBK�]\��[����X�[]Y\ˋ���BBK��BBK�\��]�\�\���X�H��[��H�[X�\�و�[��[BBK��BBZY�
P�ѓԓPU��T��Ӑ�S��S����Y�\�B�Y�
WћܛX]��\�O�ٞܘ����[��[�OHWћܛX]��\�O�ٞ�O���[��[���]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O���[��[�HWћܛX]��\�O�ٞܘ����[��[��B�����BBK�Y�H\�[�][ۈ�\\�\����\��\��X�Y�\�Y�B�BBK�]]\��[����X�[]Y\ˋ���BBK��BBK�\��]�\�\���X�H��[��H�\H�]B�BBK��BBZY�
P�ѓԓPU��T��Ӕ�TT�T������Y�\�B�Y�
WћܛX]��\�O�ٞܘ����\\�\���OHWћܛX]��\�O�ٞ�O���\\�\�����]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O���\\�\���HWћܛX]��\�O�ٞܘ����\\�\����B�����BBK�Y�H\�[�][ۈ�]�\��\H\��\��X�Y�\�Y�B�BBK�]]\��[����X�[]Y\ˋ���BBK��BBK���Y�\�X�[���M�X�]���BBK��BBZY�
P�ѓԓPU��T����U�T��TH	���Y�\�B�Y�

M�OHWћܛX]��\�O�ٞ�O�К]�\��\JH	��
OHWћܛX]��\�O�ٞ�O�К]�\��\JH
B��]\��
P�T��ӓ����JNB�[��BB^WћܛX]��\�O�ٞ�O�К]�\��\HHM�B��BBK�BBXWћܛX]��\�O�ٞ�O�����YۈH�ԓPUГ��SQӎBBXWћܛX]��\�O�ٞ�O�����YۈHWћܛX]��\�O�ٞ�O���[��[��WћܛX]��\�O�ٞ�O�К]�\��\H�BBB�BBK����\��[YH]\��HH���X�ۙHB�BBXWћܛX]��\�O�ٞ�O��]�О]\�\���HWћܛX]��\�O�ٞ�O���\\�\����WћܛX]��\�O�ٞ�O���[��[��WћܛX]��\�O�ٞ�O�К]�\��\H��BB[^W�X�Y˓�]
P�Q�U�SѕS���K���\���YY�NBBT�\�HST����ӓ���Ԏ��BBX��XZ��_B��[^W�X�Y˓�]
P�Q�U�SѕS���K���\�Y\�[�][ۈ�ܛX]H	L�[��[�H	Y�\\��H	Y]�Ћ�H	Y���YۈH	Y��[\HH	Y��BBBHWћܛX]��\�O�ٞ�O�ћܛX]Y��BBBHWћܛX]��\�O�ٞ�O���[��[��BBBHWћܛX]��\�O�ٞ�O���\\�\����BBBHWћܛX]��\�O�ٞ�O��]�О]\�\����BBBHWћܛX]��\�O�ٞ�O�����Yۋ�BBBHWћܛX]��\�O�ٞ�O�К]�\��\JN�\�]\���\�B��ʈB�PܙX]HH��X[H[��[���܈X�[��[��[��W\�[HW��X[R[��[����Z[�[��ܛX][ۈX��H��X[H\��Y��[�[�H��P���۔��X[S�[�P�����PSRS��S��W��X[R[��[��B�Q���\�HP�T��ӓ����N�K��K�H[�[\ܝ[���][ۈ��X��Y�ܙH���[�][��[��K�\�]\�P��]�\���X�X[H\��ܛHH���\��ۈ�\�B�K��Z[���[�Y�܋�\��X����Z[\�]ZX�H\����B�K�Y�H���\��ۈ\������H�H\��]�\���K��K�]\��T�H[\ܝ[���Z[]ZX�H�HP���][\K��[�H�]�\�]\��]X�H�܈H���\��ۋ�[���H]�K�HP�X^H�\��]�\���\�[[Y\���Y�HY��\�[��K��ܛX]�X��X�[ۜ��Y�ܙH��[��\��K��K�\��]�\��\���\�Y�Y\�]H�\��[�\�[�][ۈ�ܛX]K�\�HX�\X�K����K��\�]�
W��X[R[��[��O�ٞܘ��ћܛX]Y��^����WѓԓPU����BB[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H�܈��\��
	LY�\\�Y�[��[�Y�]��\JH�W��X[R[��[��O�ٞܘ����\\�\���W��X[R[��[��O�ٞܘ����[��[�W��X[R[��[��O�ٞܘ��К]�\��\JNBBZY�
W��X[R[��[��O�ٞ�O�ћܛX]Y�OHT���SѓԓPU
B�BB^BBB][��ۙY[��]��\]Y[���BBBK�����\�[�B�BBBZY�
^W���[����\�Y\ˑ��\��][�J
JB�BBBBS�]��\]Y[��HP���X[N����]�\T�]JW��X[R[��[��O�ٞܘ����\\�\���W��X[R[��[��O�ٞ�O��]�О]\�\���W��X[R[��[��O�ٞ�O���[��[�BBBY[��BBBBS�]��\]Y[��HW��X[R[��[��O�ٞܘ����\\�\�����BBB[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H�܈T���S�]
	LY�\\�Y�[��[�Y�]��\H	Y؜��W��X[R[��[��O�ٞ�O���\\�\���W��X[R[��[��O�ٞ�O���[��[�W��X[R[��[��O�ٞ�O�К]�\��\K
�W��X[R[��[��O�ٞ�O��]�О]\�\����BBBK����YH���[]H�]�H�[��[�\�\[��[ۛ���\�[���\�[��[ۛ��BBBK�����ܝ�\�\[��BBBK����ۛH�H\�ۈ�]��\]Y[��[���\��]�[�B�BBBZY�
W��X[R[��[��O�ٞ�O���\\�\���OH�]��\]Y[����BBBBXW��X[R[��[��O�ٞܘ����\\�\���OHW��X[R[��[��O�ٞ�O���\\�\����BBBBXW��X[R[��[��O�ٞܘ����[��[�OHW��X[R[��[��O�ٞ�O���[��[��BBBBXW��X[R[��[��O�ٞܘ��К]�\��\HOHM�B�BBB^BBBBT�\�HP�T��ӓ����NBBB_H[�BBBBZY�

W��X[R[��[��O���[�	�P���PSS�S���QT�JHOH
B�BBBB^BBBBBPP���X[H
�W��X[HHP���X[N��ܙX]J
NBBBBBXW��X[R[��[��O����[��H
��
HW��X[N�BBBBBZY�
W��X[HOH�S
B�BBBBB^BBBBBBSTQ�VQT��U�Q�ԓPU
���YH
TQ�VQT��U�Q�ԓPU
�HW��X[R[��[��O�ٞ�BBBBBB]�����HW��HH
��YO��ћY�L�OH
Oݘ������������BBBBBBZY�
W��X[KO�[�]
W��X[R[��[��O�ٞ�O���\\�\����BBBBBBBBBBBH�]��\]Y[���BBBBBBBBBBBHW��X[R[��[��O�ٞ�O���[��[��BBBBBBBBBBBHW��X[R[��[��O�ٞ�O��]�О]\�\����BBBBBBBBBBBHW��JJB�BBBBBBBT�\�HST����ӓ���ԎBBBBBBY[��BBBBBBBPP���X[N��\�\�W��X[H
NBBBBB_B�BBBB_B�BBBBY[��BBBB^BBBBBT�\�HST����ӓ���ԎBBBB_B�BBB_B�BB_B�BBX��XZ��BX��T���SѓԓPU��BB[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H�܈T���S�\��
	LY�\\�Y�[��[�Y�]��\H	Y؜��W��X[R[��[��O�ٞܘ����\\�\���W��X[R[��[��O�ٞܘ����[��[�W��X[R[��[��O�ٞܘ��К]�\��\K
�W��X[R[��[��O�ٞܘ���]�О]\�\���BBZY�
W��X[R[��[��O�ٞ�O�ћܛX]Y�OH��WѓԓPU��B�BB^��Y�S�P�W�P�S�BBBZY�

W��X[R[��[��O���[�	�P���PSS�S���QT�JHOH
B�BBB^BBBBK����ܙX]HHX�[����X[B�BBBB[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H�܈��]
	LY�\\�Y�[��[�Y�]��\H	Y��H�W��X[R[��[��O�ٞ�O���\\�\���W��X[R[��[��O�ٞ�O���[��[�W��X[R[��[��O�ٞ�O�К]�\��\KW��X[R[��[��O�ٞ�O��]�О]\�\����BBBBQX�T��X[H
�W��X[HHX�T��X[N��ܙX]J
NBBBBXW��X[R[��[��O����[��H
��
HW��X[N�BBBBZY�
W��X[HOH�S
B�BBBB^BBBBBZY�
W��X[KO�[�]
W��X[R[��[��O�ٞ�O���\\�\����BBBBBBBBBBHW��X[R[��[��O�ٞ�O���[��[��BBBBBBBBBBHW��X[R[��[��O�ٞ�O��]�О]\�\����BBBBBBBBBBHW��X[R[��[��O�ٞܘ���]�О]\�\���B�BBBBBBT�\�HST����ӓ���ԎBBBBBY[��BBBBBBQX�T��X[N��\�\�W��X[H
NBBBB_B�BBB_B�BBBY[��BBB^BBBBK����X�[���\�Y�X�[ۂ�BBBB[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H\��[Y�NBBBBT�\�HST����ӓ���ԎBBB_B���Y��S�P�W�P�S�BB_B�BBX��XZ��_B��[^W�X�Y˓�]
P�Q�U�SѕS���K��[���X[H�\�H	Y��\�
N\�]\���\�B��[�[�H��P���۔��X[T��JP�����PSRS��S��W��X[R[��[��P�����PST��HW��X[T��JB�Q���\�HP�T��ӓ����N��]�
P���PST��Q��QT�SPT�	�W��X[T��KO���^�JB�X��P���PST��Q��T�S�USӎ��B[^W�X�Y˓�]
P�Q�U�SѕS���K���\���Y��\���H�܈\�[�][ۈ��HH	Y�W��X[T��KO�ؑ�[��
NBX��XZ��X��P���PST��Q�������B[^W�X�Y˓�]
P�Q�U�SѕS���K��\�[�][ۈ�Y��\���H�܈�\����HH	Y�W��X[T��KO�ؔܘ�[��
NY�
��WѓԓPU��OHW��X[R[��[��O�ٞܘ��ћܛX]Y����BBTT���SѓԓPUOHW��X[R[��[��O�ٞ�O�ћܛX]Y��BBPP���X[H
�W��X[HH
P���X[H
�HW��X[R[��[��O����[��BBZY�
W��X[HOH�S
B�BB^BBB]W��X[T��KO�ؑ�[��HW��X[KO���]��Q�ܒ[�]
W��X[T��KO�ؔܘ�[��
NBBBT�\�HST����ӓ���ԎBB_B�B_B�[�Y�
T���SѓԓPUOHW��X[R[��[��O�ٞܘ��ћܛX]Y����BBH��WѓԓPU��OHW��X[R[��[��O�ٞ�O�ћܛX]Y��B^��Y�S�P�W�P�S�BBQX�T��X[H
�W��X[HH
X�T��X[H
�HW��X[R[��[��O����[��BBZY�
W��X[HOH�S
B�BB^BBB]W��X[T��KO�ؑ�[��HW��X[KO���]��Q�ܒ[�]
W��X[T��KO�ؔܘ�[��
NBBBT�\�HST����ӓ���ԎBB_B���Y��S�P�W�P�S�B_B�BX��XZ��YY�][��BT�\�HST�������S�Q��BX��XZ��_B��\�]\���\�B��[�[�H��P���۔��X[P��JP�����PSRS��S��W��X[R[��[��B�Q���\�HP�T��ӓ����N�[^W�X�Y˓�]
P�Q�U�SѕS���K�۔��X[P��HH��X[H	V�W��X[R[��[��O����[��NY�
��WѓԓPU��OHW��X[R[��[��O�ٞܘ��ћܛX]Y����BTT���SѓԓPUOHW��X[R[��[��O�ٞ�O�ћܛX]Y��PP���X[N��\�\�
P���X[H
�HW��X[R[��[��O����[��
N_B�[�Y�
T���SѓԓPUOHW��X[R[��[��O�ٞܘ��ћܛX]Y����BH��WѓԓPU��OHW��X[R[��[��O�ٞ�O�ћܛX]Y����Y�S�P�W�P�S�BQX�T��X[N��\�\�
X�T��X[H
�HW��X[R[��[��O����[��
N��Y��S�P�W�P�S�_B��K���[����Y]�T�\�HST����ӓ���Ԏ�\�]\���\�B��[�[�H��P���۔��X[T�\\�RXY\�P�����PSRS��S��W��X[R[��[��P���PSRPQT�W��X[RXY\�B�Q���\�HP�T��ӓ����N�[^W�X�Y˓�]
P�Q�U�SѕS���K��\\�H�ܘ��	Y
	L
H�YH��	Y
	L
H�Y��BBBBBBBBBBBKW��X[RXY\�O�ؔܘ�[���BBBBBBBBBBBKW��X[RXY\�O��ܘBBBBBBBBBBBKW��X[RXY\�O�ؔܘ�[��\��BBBBBBBBBBBKW��X[RXY\�O�ؑ�[���BBBBBBBBBBBKW��X[RXY\�O����BBBBBBBBBBBKW��X[RXY\�O�ؑ�[��\��BBBBBBBBBBH
N�ZY�
��WѓԓPU��OHW��X[R[��[��O�ٞܘ��ћܛX]Y����BTT���SѓԓPUOHW��X[R[��[��O�ٞ�O�ћܛX]Y��^BPP���X[H
�W��X[HH
P���X[H
�XW��X[R[��[��O����[��BB�BZY�
W��X[KO��[�^W���[����\�Y\�B�BBT�\�HST����ӓ���Ԏ_B�Y[�Y�
T���SѓԓPUOHW��X[R[��[��O�ٞܘ��ћܛX]Y����BH��WѓԓPU��OHW��X[R[��[��O�ٞ�O�ћܛX]Y��^��Y�S�P�W�P�S�BQX�T��X[H
�W��X[HH
X�T��X[H
�XW��X[R[��[��O����[��BB�BZY�
W��X[KO��[�
JB�BBT�\�HST����ӓ���Ԏ��Y��S�P�W�P�S�_B��\�]\���\�B��[�[�H��P���۔��X[U[��\\�RXY\�P�����PSRS��S��W��X[R[��[��P���PSRPQT�W��X[RXY\�B�Q���\�HP�T��ӓ����N�[^W�X�Y˓�]
P�Q�U�SѕS���K�[��\\�H�ܘ��	Y�YH��	Y�Y��BBBBBBBBBBKW��X[RXY\�O�ؔܘ�[���BBBBBBBBBBKW��X[RXY\�O�ؔܘ�[��\��BBBBBBBBBBKW��X[RXY\�O�ؑ�[���BBBBBBBBBBKW��X[RXY\�O�ؑ�[��\��BBBBBBBBBBJNY�
��WѓԓPU��OHW��X[R[��[��O�ٞܘ��ћܛX]Y����BTT���SѓԓPUOHW��X[R[��[��O�ٞ�O�ћܛX]Y��PP���X[H
�W��X[HH
P���X[H
�XW��X[R[��[��O����[��Q���]��HHW��X[RXY\�O�ؑ�[��B�ZY�
W��X[KO���JW��X[RXY\�O���	��]��JH	��
�]��HHW��X[RXY\�O�ؑ�[��
JB�^BXW��X[RXY\�O�ؑ�[��\�H�]��NBBT�\�HST����ӓ���ԎB_B�_B�[�Y�
T���SѓԓPUOHW��X[R[��[��O�ٞܘ��ћܛX]Y����BH��WѓԓPU��OHW��X[R[��[��O�ٞ�O�ћܛX]Y����Y�S�P�W�P�S�BQX�T��X[H
�W��X[HH
X�T��X[H
�XW��X[R[��[��O����[��BQ���]��HHW��X[RXY\�O�ؑ�[��BB�BZY�
W��X[KO���JW��X[RXY\�O���	��]��JH	��
�]��HHW��X[RXY\�O�ؑ�[��
JB�B^BBXW��X[RXY\�O�ؑ�[��\�H�]��NBBT�\�HST����ӓ���Ԏ_B���Y��S�P�W�P�S�_B��\�]\���\�B��[�[�H��P���۔��X[P���\�
P�����PSRS��S��W��X[R[��[��P�����PSRPQT�W��X[RXY\�B�Q���\�HP�T��ӓ����N�ZY�
��WѓԓPU��OHW��X[R[��[��O�ٞܘ��ћܛX]Y����BTT���SѓԓPUOHW��X[R[��[��O�ٞ�O�ћܛX]Y��^B[^W�X�Y˓�]
P�Q�U�SѕS���K�۔��X[P���\�Ԑ�H�
[��JH�N�BPP���X[H
�W��X[HH
P���X[H
�HW��X[R[��[��O����[��BZY�
W��X[HOH�S
B�B^BBZY�
W��X[KO����\��Y��\�W��X[RXY\�
JB�BBBT�\�HST����ӓ���ԎB_B�_B�Y[�Y�
T���SѓԓPUOHW��X[R[��[��O�ٞܘ��ћܛX]Y����BH��WѓԓPU��OHW��X[R[��[��O�ٞ�O�ћܛX]Y��^B[^W�X�Y˓�]
P�Q�U�SѕS���K�۔��X[P���\�Ԑ�HT�X�JH�N���Y�S�P�W�P�S�BQX�T��X[H
�W��X[HH
X�T��X[H
�HW��X[R[��[��O����[��BZY�
W��X[HOH�S
B�B^BBZY�
W��X[KO����\��Y��\�W��X[RXY\�
JB�BBBT�\�HST����ӓ���ԎB_B���Y��S�P�W�P�S�_B�Y[��B[^W�X�Y˓�]
P�Q�U�SѕS���K�۔��X[P���\�[��ܝY���\��ۈ�N�\�]\���\�B�����P����TћܛX]�ܒ[�^
�����W��^��Q�ԓPUV	�WћܛX][��ۙY�ܝW��[��P��ԓPUURS��ԓPU�T��H����Z[������N�\�[\���ԓPUURS��ԓPU�T����ZY�
W��^�]�]W�X�K���J
JB�^K�]WћܛX]�К]�\��\HHM�B]WћܛX]�К]�\��\HHB�BK����[�H[ܙH�[��[[�\�[ۛ��\�[����\�\�[�X[X�[��[
B�K�]WћܛX]���[��[�H��W�S��S��HH[�
W��^	H��W�S��S��JNB�B]WћܛX]�����YۈHN�B]WћܛX]���\\�\���H�]�]W�X�V�W��^K���\]Y[��B]WћܛX]��]�О]\�\���H�]�]W�X�V�W��^K��]�]H
�L�BZY�
�]�]W�X�V�W��^K���\]Y[���H\Y�ٜ�\V�V�Wє�TW�Q�LWJB�BBP�����HHLML�BY[��BBP�����HHM͎B�B]WћܛX]���[��[�H�]�]W�X�V�W��^K��[��[���B]WћܛX]�ؔ��HH��[يTQ�VQT��U�Q�ԓPU
HH��[ي��Q�ԓPUV
NBSTQ�VQT��U�Q�ԓPU
�\�ܛX]H
TQ�VQT��U�Q�ԓPU
�H	�WћܛX]B]\�ܛX]O��HNBK�\�\�HۛH�HH����ۛ�Y���Д�܈P���B]\�ܛX]O��ћY�H�
�
�]�]W�X�V�W��^K�[�HOH������O���NB]\�ܛX]O�����^�HH�����H
�WћܛX]��]�О]\�\����WћܛX]���\\�\����B]\�ܛX]O����[Y\�\����HNB]\�ܛX]O���X�[^HH��M�ۈ�B��������\�]HH��[���H\���X]H�\�[�[�B�Y�
�]�]W�X�V�W��^K�[�HOH������B���[��J[\�Y�	Y؜�P��	\ȋWћܛX]���\\�\���WћܛX]��]�О]\�\�����L
WћܛX]���[��[�OHJOȓ[ۛȎ���\�[ȊN[����[��J[\�Y�	Y؜�Д�	\ȋWћܛX]���\\�\���WћܛX]��]�О]\�\�����L
WћܛX]���[��[�OHJOȓ[ۛȎ���\�[ȊN�][P�]U�YP�\����P���P�T�Q[\LKW��[��P��ԓPUURS��ԓPU�T��B�B����P������ܛX]�ܒ[�^
�����W��^��Q�ԓPUV	�WћܛX][��ۙY�ܝW��[��P��ԓPUURS��ԓPU�T��H����]WћܛX]���[��[�H��W�S��S��HH[�
W��^	H��W�S��S��JN]WћܛX]�К]�\��\HHM�]WћܛX]�����YۈHWћܛX]���[��[��WћܛX]�К]�\��\H���Q��W�[��[��\[�[�HW��^���W�S��S��N�K��\��TQ���\]Y[��\ZY�
W�[��[��\[�[���Wє�TW�Q�B�^B]WћܛX]���\\�\���H\Y�ٜ�\V��[��[��\[�[�N_B�Y[��^BXW�[��[��\[�[�OH��Wє�TW�Q�B]WћܛX]���\\�\���H\Y̗ٜ�\V��[��[��\[�[�N_B��]WћܛX]��]�О]\�\���HWћܛX]���\\�\����WћܛX]���[��[��WћܛX]�К]�\��\H�B����P�����[X�\�[��[�ћܛX]�H����\�]\���]�]W�X�K���J
NB����P���\�X\��]
���[���\]Y[�����[��]�]K���[��[��[�����Y��H�\�\�[ۗܘ][�H��J��\]Y[��
��
��[��[����J�]�]H
�L
N��^W�X�Y˓�]
P�Q�U�SѕS��P�Q���\�\�[ۗܘ][�Y���\H	Y�]�]H	Y�[��[�Y��\�\�[ۗܘ][���\]Y[���]�]K�[��[��ZY�^W���[����\�Y\ˑ��\��][�J
JB�B\�]\��
�\�\�[ۗܘ][�H^W���[����\�Y\ˑ��\��][�JNY[��]\���YNB����P����Z[�]�]UX�J
B�[^W�X�Y˓�]
�[�\�[���Z[�]�]UX�H�N�K��[HX�B�][��ۙY[��[��[�]�]K��\NB�X�]�]W�X�K��X\�
N�K�Д��]�]\Y�܈
�[��[H�[��[��W�S��S��N�[��[
�B�^BK�TQ�B�BY�܈
��\HHٜ�\H��Wє�TW�Q�ٜ�\J�B�B^BBY�܈
�]�]HHؚ]�]H��WВU�UW�Q�ؚ]�]J�B�BB^�BBBZY�
[^W���[����\�Y\ˑ��\��][�J
H\�X\��]
\Y�ٜ�\Vٜ�\WK\Y�ؚ]�]Vؚ]�]WK�[��[
�JB�BBB^BBBBX�]�]W�[H�]�]W�X�W�\BBBBB�BBBBX�]�]W�X�W�\���\]Y[��H\Y�ٜ�\Vٜ�\WNBBBBX�]�]W�X�W�\��]�]HH\Y�ؚ]�]Vؚ]�]WNBBBBX�]�]W�X�W�\��[��[�H�[��[
�BBBBX�]�]W�X�W�\�[�HH������BBBBX�]�]W�X�K�\�ؘX��]�]W�X�W�\
NBBB_B�BB_B�B_B�BK�TQ�RH�RK�B�BY�܈
��\HHٜ�\H��Wє�TW�Qٜ̎�\J�B�B^BBY�܈
�]�]HHؚ]�]H��WВU�UW�Qؚ̎]�]J�B�BB^BBBZY�
[^W���[����\�Y\ˑ��\��][�J
H\�X\��]
\Y̗ٜ�\Vٜ�\WK\Yؚ̗]�]Vؚ]�]WK�[��[
�JB�BBB^BBBBX�]�]W�[H�]�]W�X�W�\��]�]W�X�W�\���\]Y[��H\Y̗ٜ�\Vٜ�\WNBBBBX�]�]W�X�W�\��]�]HH\Yؚ̗]�]Vؚ]�]WNBBBBX�]�]W�X�W�\��[��[�H�[��[
�BBBBX�]�]W�X�W�\�[�HH������BBBBX�]�]W�X�K�\�ؘX��]�]W�X�W�\
NBBB_B�BB_B�B_B�_B��ZY�
^W���[����\�Y\ˑ�X���][�J
JB�K�P���]�]\^BY�܈
�[��[H�[��[��W�S��S��N�[��[
�B�B^BBK�TQ�B�BBY�܈
��\HHٜ�\H��Wє�TW�Q�ٜ�\J�B�BB^BBBY�܈
�]�]HH^W���[����\�Y\ˑ�X���]�]SX^

NBBBBH�]�]H�H^W���[����\�Y\ˑ�X���]�]SZ[�
N��BBBH�]�]HOH^W���[����\�Y\ˑ�X���]�]T�\

JB�BBB^BBBBZY�
�]�]H�H\Y�ؚ]�]V�V�WВU�UW�Q�LWH	��
[^W���[����\�Y\ˑ��\��][�J
H\�X\��]
\Y�ٜ�\Vٜ�\WK�]�]K�[��[
�JJB�BBBB^BBBBBX�]�]W�[H�]�]W�X�W�\BBBBBB�BBBBBX�]�]W�X�W�\���\]Y[��H\Y�ٜ�\Vٜ�\WNBBBBBX�]�]W�X�W�\��]�]HH�]�]NBBBBBX�]�]W�X�W�\��[��[�H�[��[
�BBBBBX�]�]W�X�W�\�[�HH������BBBBBX�]�]W�X�K�\�ؘX��]�]W�X�W�\
NBBBB_B�BBB_B�BB_B�BBK�TQ�RH�RK�B�BBY�܈
��\HHٜ�\H��Wє�TW�Qٜ̎�\J�B�BB^BBBY�܈
�]�]HH^W���[����\�Y\ˑ�X���]�]SX^

NBBBBH�]�]H�H^W���[����\�Y\ˑ�X���]�]SZ[�
N��BBBH�]�]HOH^W���[����\�Y\ˑ�X���]�]T�\

JB�BBB^BBBBZY�
�]�]H�H\Yؚ̗]�]V�V�WВU�UW�Q̋LWH	��
[^W���[����\�Y\ˑ��\��][�J
H\�X\��]
\Y̗ٜ�\Vٜ�\WK�]�]K�[��[
�JJB�BBBB^BBBBBX�]�]W�[H�]�]W�X�W�\BBBBBB�BBBBBX�]�]W�X�W�\���\]Y[��H\Y̗ٜ�\Vٜ�\WNBBBBBX�]�]W�X�W�\��]�]HH�]�]NBBBBBX�]�]W�X�W�\��[��[�H�[��[
�BBBBBX�]�]W�X�W�\�[�HH������BBBBBX�]�]W�X�K�\�ؘX��]�]W�X�W�\
NBBBB_B�BBB_B�BB_B�B_B�_B��K���[���H��\]Y[��ؚ]�]K�[��[�\�����
�]�]W�X�K��Y��
K�]�]W�X�K�[�

JN�ʂ^BK�\�^H\��BZ[�OLBY�܈
OL�O�]�]W�X�K���J
N��B�B^BB[^W�X�Y˓�]
��]�]W�X�V�K���\]Y[��H	Y�K�]�]W�X�V�K���\]Y[��NBB[^W�X�Y˓�]
��]�]W�X�V�K��]�]HH	Y�K�]�]W�X�V�K��]�]JNBB[^W�X�Y˓�]
��]�]W�X�V�K��[��[H	Y�K�]�]W�X�V�K��[��[�BB[^W�X�Y˓�]
��]�]W�X�V�K�P��H	\���K
�]�]W�X�V�K�[�HOH������OȐP�����Д��NB_B�_J��[^W�X�Y˓�]
�X]�[���Z[�]�]UX�H�NB