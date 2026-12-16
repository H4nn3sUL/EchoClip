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
	\version \$Id: AEncodeProperties.cpp,v 1.9 2006/12/25 21:37:34 robert Exp $
*/

#if !defined(STRICT)
#define STRICT
#endif // !defined(STRICT)

#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <assert.h>

#ifdef _MSC_VER
// no problem with unknown pragmas
#pragma warning(disable: 4068)
#endif

#include "resource.h"
#include <lame.h>
#include "adebug.h"
#include "AEncodeProperties.h"
#include "ACM.h"
//#include "AParameters/AParameters.h"

#ifndef TTS_BALLOON
#define TTS_BALLOON            0x40
#endif // TTS_BALLOON

const unsigned int AEncodeProperties::the_Bitrates[18] = {320, 256, 224, 192, 160, 144, 128, 112, 96, 80, 64, 56, 48, 40, 32, 24, 16, 8 };
const unsigned int AEncodeProperties::the_MPEG1_Bitrates[14] = {320, 256, 224, 192, 160, 128, 112, 96, 80, 64, 56, 48, 40, 32 };
const unsigned int AEncodeProperties::the_MPEG2_Bitrates[14] = {160, 144, 128, 112, 96, 80, 64, 56, 48, 40, 32, 24, 16, 8};
const unsigned int AEncodeProperties::the_ChannelModes[3] = { STEREO, JOINT_STEREO, DUAL_CHANNEL };
//const char         AEncodeProperties::the_Presets[][13] = {"None", "CD", "Studio", "Hi-Fi", "Phone", "Voice", "Radio", "Tape", "FM", "AM", "SW"};
//const LAME_QUALTIY_PRESET AEncodeProperties::the_Presets[] = {LQP_NOPRESET, LQP_R3MIX_QUALITY, LQP_NORMAL_QUALITY, LQP_LOW_QUALITY, LQP_HIGH_QUALITY, LQP_VERYHIGH_QUALITY, LQP_VOICE_QUALITY, LQP_PHONE, LQP_SW, LQP_AM, LQP_FM, LQP_VOICE, LQP_RADIO, LQP_TAPE, LQP_HIFI, LQP_CD, LQP_STUDIO};
//const unsigned int AEncodeProperties::the_SamplingFreqs[9] = { 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000 };

ToolTipItem AEncodeProperties::Tooltips[13]={
	{ IDC_CHECK_ENC_ABR, "Allow encoding with an average bitrate\r\ninstead of a constant one.\r\n\r\nIt can improve the quality for the same bitrate." },
	{ IDC_CHECK_COPYRIGHT, "Mark the encoded data as copyrighted." },
	{ IDC_CHECK_CHECKSUM, "Put a checksum in the encoded data.\r\n\r\nThis can make the file less sensitive to data loss." },
	{ IDC_CHECK_ORIGINAL, "Mark the encoded data as an original file." },
	{ IDC_CHECK_PRIVATE, "Mark the encoded data as private." },
	{ IDC_COMBO_ENC_STEREO, "Select the type of stereo mode used for encoding:\r\n\r\n- Stereo : the usual one\r\n- Joint-Stereo : mix both channel to achieve better compression\r\n- Dual Channel : treat both channel as separate" },
	{ IDC_STATIC_DECODING, "Decoding not supported for the moment by the codec." },
	{ IDC_CHECK_ENC_SMART, "Disable bitrate when there is too much compression.\r\n(default 1:15 ratio)" },
	{ IDC_STATIC_CONFIG_VERSION, "Version of this codec.\r\n\r\nvX.X.X is the version of the codec interface.\r\nX.XX is the version of the encoding engine." },
	{ IDC_SLIDER_AVERAGE_MIN, "Select the minimum Average Bitrate allowed." },
	{ IDC_SLIDER_AVERAGE_MAX, "Select the maximum Average Bitrate allowed." },
	{ IDC_SLIDER_AVERAGE_STEP, "Select the step of Average Bitrate between the min and max.\r\n\r\nA step of 5 between 152 and 165 means you have :\r\n165, 160 and 155" },
	{ IDC_SLIDER_AVERAGE_SAMPLE, "Check the resulting values of the (min,max,step) combination.\r\n\r\nUse the keyboard to navigate (right -> left)." },
};
//int AEncodeProperties::tst = 0;

/*
#pragma argsused
static UINT CALLBACK DLLFindCallback(
  HWND hdlg,      // handle to child dialog box
  UINT uiMsg,     // message identifier
  WPARAM wParam,  // message parameter
  LPARAM lParam   // message parameter
  )
{
	UINT result = 0;

	switch (uiMsg)
	{
		case WM_NOTIFY:
			OFNOTIFY * info = (OFNOTIFY *)lParam;
			if (info->hdr.code == CDN_FILEOK)
			{
				result = 1; // by default we don't accept the file

				// Check if the selected file is a valid DLL with all the required functions
				ALameDLL * tstFile = new ALameDLL;
				if (tstFile != NULL)
				{
					if (tstFile->Load(info->lpOFN->lpstrFile))
					{
						result = 0;
					}

					delete tstFile;
				}

				if (result == 1)
				{
					TCHAR output[250];
					::LoadString(AOut::GetInstance(),IDS_STRING_DLL_UNRECOGNIZED,output,250);
					AOut::MyMessageBox( output, MB_OK|MB_ICONEXCLAMATION, hdlg);
					SetWindowLong(hdlg, DWL_MSGRESULT , -100);
				}
			}
	}

	return result;
}

#pragma argsused
static int CALLBACK BrowseFolderCallbackroc(
    HWND hwnd,
    UINT uMsg,
    LPARAM lParam,
    LPARAM lpData
    )
{
	AEncodeProperties * the_prop;
	the_prop = (AEncodeProperties *) lpData;


	if (uMsg == BFFM_INITIALIZED)
	{
//		char FolderName[MAX_PATH];
//		SHGetPathFromIDList((LPITEMIDLIST) lParam,FolderName);
//ADbg tst;
//tst.OutPut("init folder to %s ",the_prop->GetOutputDirectory());
//		CreateFile();
		::SendMessage(hwnd, BFFM_SETSELECTION, (WPARAM)TRUE, (LPARAM)the_prop->GetOutputDirectory());
	}/* else if (uMsg == BFFM_SELCHANGED)
	{
		// verify that the folder is writable
//		::SendMessage(hwnd, BFFM_ENABLEOK, 0, (LPARAM)0); // disable
		char FolderName[MAX_PATH];
		SHGetPathFromIDList((LPITEMIDLIST) lParam, FolderName);
		
//		if (CreateFile(FolderName,STANDARD_RIGHTS_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL) == INVALID_HANDLE_VALUE)
		if ((GetFileAttributes(FolderName) & FILE_ATTRIBUTE_DIRECTORY) != 0)
			::SendMessage(hwnd, BFFM_ENABLEOK, 0, (LPARAM)1); // enable
		else
			::SendMessage(hwnd, BFFM_ENABLEOK, 0, (LPARAM)0); // disable
//ADbg tst;
//tst.OutPut("change folder to %s ",FolderName);
	}* /

	return 0;
}
*/
#pragma argsused
static BOOL CALLBACK ConfigProc(
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
  )
{
	BOOL bResult;
	AEncodeProperties * the_prop;
	the_prop = (AEncodeProperties *) GetProp(hwndDlg, "AEncodeProperties-Config");

	switch (uMsg) {
		case WM_COMMAND:
			if (the_prop != NULL)
			{
				bResult = the_prop->HandleDialogCommand( hwndDlg, wParam, lParam);
			}
			break;
		case WM_INITDIALOG:
			assert(the_prop == NULL);

			the_prop = (AEncodeProperties *) lParam;
			the_prop->my_debug.OutPut("there hwnd = 0x%08X",hwndDlg);

			assert(the_prop != NULL);

			SetProp(hwndDlg, "AEncodeProperties-Config", the_prop);

			the_prop->InitConfigDlg(hwndDlg);

			bResult = TRUE;
			break;

		case WM_HSCROLL:
			// check if it's the ABR sliders
			if ((HWND)lParam == GetDlgItem(hwndDlg,IDC_SLIDER_AVERAGE_MIN))
			{
				the_prop->UpdateDlgFromSlides(hwndDlg);
			}
			else if ((HWND)lParam == GetDlgItem(hwndDlg,IDC_SLIDER_AVERAGE_MAX))
			{
				the_prop->UpdateDlgFromSlides(hwndDlg);
			}
			else if ((HWND)lParam == GetDlgItem(hwndDlg,IDC_SLIDER_AVERAGE_STEP))
			{
				the_prop->UpdateDlgFromSlides(hwndDlg);
			}
			else if ((HWND)lParam == GetDlgItem(hwndDlg,IDC_SLIDER_AVERAGE_SAMPLE))
			{
				the_prop->UpdateDlgFromSlides(hwndDlg);
			}
			break;

		case WM_NOTIFY:
			if (TTN_GETDISPINFO == ((LPNMHDR)lParam)->code) {
				NMTTDISPINFO *lphdr = (NMTTDISPINFO *)lParam;
				UINT id = (lphdr->uFlags & TTF_IDISHWND) ? GetWindowLong((HWND)lphdr->hdr.idFrom, GWL_ID) : lphdr->hdr.idFrom;

				*lphdr->lpszText = 0;

				SendMessage(lphdr->hdr.hwndFrom, TTM_SETMAXTIPWIDTH, 0, 5000);

				for(int i=0; i<sizeof AEncodeProperties::Tooltips/sizeof AEncodeProperties::Tooltips[0]; ++i) {
					if (id == AEncodeProperties::Tooltips[i].id)
						lphdr->lpszText = const_cast<char *>(AEncodeProperties::Tooltips[i].tip);
				}

				return TRUE;
			}
			break;

		default:
			bResult = FALSE; // will be treated by DefWindowProc
	}
	return bResult;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
/**
	\class AEncodeProperties
*/


const char * AEncodeProperties::GetChannelModeString(int a_channelID) const
{
	assert(a_channelID < sizeof(the_ChannelModes));

	switch (a_channelID) {
		case 0:
			return "Stereo";
		case 1:
			return "Joint-stereo";
		case 2:
			return "Dual Channel";
		default:
			assert(a_channelID);
			return NULL;
	}
}

const int AEncodeProperties::GetBitrateString(char * string, int string_size, int a_bitrateID) const
{
	assert(a_bitrateID < sizeof(the_Bitrates));
	assert(string != NULL);

	if (string_size >= 4)
		return wsprintf(string,"%d",the_Bitrates[a_bitrateID]);
	else
		return -1;
}

const unsigned int AEncodeProperties::GetChannelModeValue() const
{
	assert(nChannelIndex < sizeof(the_ChannelModes));

	return the_ChannelModes[nChannelIndex];
}

const unsigned int AEncodeProperties::GetBitrateValue() const
{
	assert(nMinBitrateIndex < sizeof(the_Bitrates));

	return the_Bitrates[nMinBitrateIndex];
}

inline const int AEncodeProperties::GetBitrateValueMPEG2(DWORD & bitrate) const
{
	int i;

	for (i=0;i<sizeof(the_MPEG2_Bitrates)/sizeof(unsigned int);i++)
	{
		if (the_MPEG2_Bitrates[i] == the_Bitrates[nMinBitrateIndex])
		{
			bitrate = the_MPEG2_Bitrates[i];
			return 0;
		}
		else if (the_MPEG2_Bitrates[i] < the_Bitrates[nMinBitrateIndex])
		{
			bitrate = the_MPEG2_Bitrates[i];
			return -1;
		}
	}
	
	bitrate = 160;
	return -1;
}

inline const int AEncodeProperties::GetBitrateValueMPEG1(DWORD & bitrate) const
{
	int i;

	for (i=sizeof(the_MPEG1_Bitrates)/sizeof(unsigned int)-1;i>=0;i--)
	{
		if (the_MPEG1_Bitrates[i] == the_Bitrates[nMinBitrateIndex])
		{
			bitrate = the_MPEG1_Bitrates[i];
			return 0;
		}
		else if (the_MPEG1_Bitrates[i] > the_Bitrates[nMinBitrateIndex])
		{
			bitrate = the_MPEG1_Bitrates[i];
			return 1;
		}
	}
	
	bitrate = 32;
	return 1;
}
/*
const int AEncodeProperties::GetBitrateValue(DWORD & bitrate, const DWORD MPEG_Version) const
{
	assert((MPEG_Version == MPEG1) || (MPEG_Version == MPEG2));
	assert(nMinBitrateIndex < sizeof(the_Bitrates));

	if (MPEG_Version == MPEG2)
		return GetBitrateValueMPEG2(bitrate);
	else
		return GetBitrateValueMPEG1(bitrate);
}
/*
const char * AEncodeProperties::GetPresetModeString(const int a_presetID) const
{
	assert(a_presetID < sizeof(the_Presets));

	switch (a_presetID) {
		case 1:
			return "r3mix";
		case 2:
			return "Normal";
		case 3:
			return "Low";
		case 4:
			return "High";
		case 5:
			return "Very High";
		case 6:
			return "Voice";
		case 7:
			return "Phone";
		case 8:
			return "SW";
		case 9:
			return "AM";
		case 10:
			return "FM";
		case 11:
			return "Voice";
		case 12:
			return "Radio";
		case 13:
			return "Tape";
		case 14:
			return "Hi-Fi";
		case 15:
			return "CD";
		case 16:
			return "Studio";
		default:
			return "None";
	}
}

const LAME_QUALTIY_PRESET AEncodeProperties::GetPresetModeValue() const
{
	assert(nPresetIndex < sizeof(the_Presets));

	return the_Presets[nPresetIndex];
}
*/
bool AEncodeProperties::Config(const HINSTANCE Hinstance, const HWND HwndParent)
{
	//WM_INITDIALOG ?

	// remember the instance to retreive strings
//	hDllInstance = Hinstance;

	my_debug.OutPut("here");
	int ret = ::DialogBoxParam(Hinstance, MAKEINTRESOURCE(IDD_CONFIG), HwndParent, ::ConfigProc, (LPARAM) this);
/*	if (ret == -1)
	{
		LPVOID lpMsgBuf;
		FormatMessage( 
			FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			FORMAT_MESSAGE_FROM_SYSTEM | 
			FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			GetLastError(),
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
			(LPTSTR) &lpMsgBuf,
			0,
			NULL 
		);
		// Process any inserts in lpMsgBuf.
		// ...
		// Display the string.
		AOut::MyMessageBox( (LPCTSTR)lpMsgBuf, MB_OK | MB_ICONINFORMATION );
		// Free the buffer.
		LocalFree( lpMsgBuf );	
		return false;
	}
*/	
	return true;
}

bool AEncodeProperties::InitConfigDlg(HWND HwndDlg)
{
	// get all the required strings
//	TCHAR Version[5];
//	LoadString(hDllInstance, IDS_STRING_VERSION, Version, 5);

	int i;

	// Add required channel modes
	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_ENC_STEREO), CB_RESETCONTENT , NULL, NULL);
	for (i=0;i<GetChannelLentgh();i++)
		SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_ENC_STEREO), CB_ADDSTRING, NULL, (LPARAM) GetChannelModeString(i));

	char tmp[20];
	wsprintf(tmp, "v%s",ACM::GetVersionString());
	SetWindowText( GetDlgItem( HwndDlg, IDC_STATIC_CONFIG_VERSION), tmp);

	// Add all possible re-sampling freq
/*	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_SAMPLEFREQ), CB_RESETCONTENT , NULL, NULL);
	char tmp[10];
	for (i=0;i<sizeof(the_SamplingFreqs)/sizeof(unsigned int);i++)
	{
		wsprintf(tmp, "%d", the_SamplingFreqs[i]);
		SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_SAMPLEFREQ), CB_ADDSTRING, NULL, (LPARAM) tmp );
	}
*/	

	// Add required bitrates
/*	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_BITRATE), CB_RESETCONTENT , NULL, NULL);
	for (i=0;i<GetBitrateLentgh();i++)
	{
		GetBitrateString(tmp, 5, i);
		SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_BITRATE), CB_ADDSTRING, NULL, (LPARAM) tmp );
	}

	// Add bitrates to the VBR combo box too
	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_MAXBITRATE), CB_RESETCONTENT , NULL, NULL);
	for (i=0;i<GetBitrateLentgh();i++)
	{
		GetBitrateString(tmp, 5, i);
		SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_MAXBITRATE), CB_ADDSTRING, NULL, (LPARAM) tmp );
	}

	// Add VBR Quality Slider
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_QUALITY), TBM_SETRANGE, TRUE, MAKELONG(0,9));

	// Add presets
	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_PRESET), CB_RESETCONTENT , NULL, NULL);
	for (i=0;i<GetPresetLentgh();i++)
		SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_PRESET), CB_ADDSTRING, NULL, (LPARAM) GetPresetModeString(i));
*/

	// Add ABR Sliders
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MIN), TBM_SETRANGE, TRUE, MAKELONG(8,320));
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MAX), TBM_SETRANGE, TRUE, MAKELONG(8,320));
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_STEP), TBM_SETRANGE, TRUE, MAKELONG(1,16));

	// Tool-Tip initialiasiation
	TOOLINFO ti;
	HWND ToolTipWnd;
	char DisplayStr[30] = "test tooltip";

	ToolTipWnd = CreateWindowEx(WS_EX_TOPMOST,
        TOOLTIPS_CLASS,
        NULL,
        WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP|TTS_BALLOON ,		
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        HwndDlg,
        NULL,
        NULL,
        NULL
        );

	SetWindowPos(ToolTipWnd,
        HWND_TOPMOST,
        0,
        0,
        0,
        0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    /* INITIALIZE MEMBERS OF THE TOOLINFO STRUCTURE */
	ti.cbSize		= sizeof(TOOLINFO);
	ti.uFlags		= TTF_SUBCLASS | TTF_IDISHWND;
	ti.hwnd			= HwndDlg;
	ti.lpszText		= LPSTR_TEXTCALLBACK;
    
    /* SEND AN ADDTOOL MESSAGE TO THE TOOLTIP CONTROL WINDOW */
	for(i=0; i<sizeof Tooltips/sizeof Tooltips[0]; ++i) {
		ti.uId			= (WPARAM)GetDlgItem(HwndDlg, Tooltips[i].id);

		if (ti.uId)
			SendMessage(ToolTipWnd, TTM_ADDTOOL, 0, (LPARAM)&ti);
	}

my_debug.OutPut("call UpdateConfigs");

	UpdateConfigs(HwndDlg);

my_debug.OutPut("call UpdateDlgFromValue");

	UpdateDlgFromValue(HwndDlg);


	my_debug.OutPut("finished InitConfigDlg");


	return true;
}

bool AEncodeProperties::UpdateDlgFromValue(HWND HwndDlg)
{
	// get all the required strings
//	TCHAR Version[5];
//	LoadString(hDllInstance, IDS_STRING_VERSION, Version, 5);

	int i;

	// Check boxes if required
	::CheckDlgButton( HwndDlg, IDC_CHECK_CHECKSUM,     GetCRCMode()        ?BST_CHECKED:BST_UNCHECKED );
	::CheckDlgButton( HwndDlg, IDC_CHECK_ORIGINAL,     GetOriginalMode()   ?BST_CHECKED:BST_UNCHECKED );
	::CheckDlgButton( HwndDlg, IDC_CHECK_PRIVATE,      GetPrivateMode()    ?BST_CHECKED:BST_UNCHECKED );
	::CheckDlgButton( HwndDlg, IDC_CHECK_COPYRIGHT,    GetCopyrightMode()  ?BST_CHECKED:BST_UNCHECKED );
	::CheckDlgButton( HwndDlg, IDC_CHECK_ENC_SMART,    GetSmartOutputMode()?BST_CHECKED:BST_UNCHECKED );
	::CheckDlgButton( HwndDlg, IDC_CHECK_ENC_ABR,      GetAbrOutputMode()  ?BST_CHECKED:BST_UNCHECKED );
//	::CheckDlgButton( HwndDlg, IDC_CHECK_RESERVOIR,    !GetNoBiResMode() ?BST_CHECKED:BST_UNCHECKED );
//	::CheckDlgButton( HwndDlg, IDC_CHECK_XINGVBR,      GetXingFrameMode()?BST_CHECKED:BST_UNCHECKED );
//	::CheckDlgButton( HwndDlg, IDC_CHECK_RESAMPLE,     GetResampleMode() ?BST_CHECKED:BST_UNCHECKED );
//	::CheckDlgButton( HwndDlg, IDC_CHECK_CHANNELFORCE, bForceChannel     ?BST_CHECKED:BST_UNCHECKED );
	
	// Add required channel modes
	for (i=0;i<GetChannelLentgh();i++)
	{
		if (i == nChannelIndex)
		{
			SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_ENC_STEREO), CB_SETCURSEL, i, NULL);
			break;
		}
	}

	// Add VBR Quality
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MIN), TBM_SETPOS, TRUE, AverageBitrate_Min);
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MAX), TBM_SETPOS, TRUE, AverageBitrate_Max);
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_STEP), TBM_SETPOS, TRUE, AverageBitrate_Step);
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_SAMPLE), TBM_SETPOS, TRUE, AverageBitrate_Max);

	UpdateDlgFromSlides(HwndDlg);

	EnableAbrOptions(HwndDlg, GetAbrOutputMode());
//	UpdateAbrSteps(AverageBitrate_Min, AverageBitrate_Max, AverageBitrate_Step);
	// Add all possible re-sampling freq
/*	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_SAMPLEFREQ), CB_SETCURSEL, nSamplingFreqIndex, NULL);
	

	// Add required bitrates
	for (i=0;i<GetBitrateLentgh();i++)
	{
		if (i == nMinBitrateIndex)
		{
			SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_BITRATE), CB_SETCURSEL, i, NULL);
			break;
		}
	}

	// Add bitrates to the VBR combo box too
	for (i=0;i<GetBitrateLentgh();i++)
	{
		if (i == nMaxBitrateIndex)
		{
			SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_MAXBITRATE), CB_SETCURSEL, i, NULL);
			break;
		}
	}

//	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_QUALITY), TBM_SETRANGE, TRUE, MAKELONG(0,9));

	char tmp[3];
	wsprintf(tmp,"%d",VbrQuality);
	SetWindowText(GetDlgItem( HwndDlg, IDC_CONFIG_QUALITY), tmp);
	SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_QUALITY), TBM_SETPOS, TRUE, VbrQuality);
	
	wsprintf(tmp,"%d",AverageBitrate);
	SetWindowText(GetDlgItem( HwndDlg, IDC_EDIT_AVERAGE), tmp);
	
	// Display VBR settings if needed
	AEncodeProperties::DisplayVbrOptions(HwndDlg, mBRmode);

	// Display Resample settings if needed
	if (GetResampleMode())
	{
		::EnableWindow(::GetDlgItem(HwndDlg,IDC_COMBO_SAMPLEFREQ), TRUE);
	}
	else
	{
		::EnableWindow(::GetDlgItem(HwndDlg,IDC_COMBO_SAMPLEFREQ), FALSE);
	}


	// Add presets
	for (i=0;i<GetPresetLentgh();i++)
	{
		if (i == nPresetIndex)
		{
			SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_PRESET), CB_SETCURSEL, i, NULL);
			break;
		}
	}

	// Add User configs
//	SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_SETTINGS), CB_RESETCONTENT , NULL, NULL);
	::SetWindowText(::GetDlgItem( HwndDlg, IDC_EDIT_OUTPUTDIR), OutputDir.c_str());
*/
	/**
		\todo Select the right saved config
	*/

	return true;
}

bool AEncodeProperties::UpdateValueFromDlg(HWND HwndDlg)
{
	nChannelIndex      = SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_ENC_STEREO),   CB_GETCURSEL, NULL, NULL);
//	nMinBitrateIndex   = SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_BITRATE),    CB_GETCURSEL, NULL, NULL);
//	nMaxBitrateIndex   = SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_MAXBITRATE), CB_GETCURSEL, NULL, NULL);
//	nPresetIndex       = SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_PRESET),     CB_GETCURSEL, NULL, NULL);
//	VbrQuality         = SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_QUALITY), TBM_GETPOS , NULL, NULL);
//	nSamplingFreqIndex = SendMessage(GetDlgItem( HwndDlg, IDC_COMBO_SAMPLEFREQ), CB_GETCURSEL, NULL, NULL);

	bCRC          = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_CHECKSUM)     == BST_CHECKED);
	bCopyright    = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_COPYRIGHT)    == BST_CHECKED);
	bOriginal     = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_ORIGINAL)     == BST_CHECKED);
	bPrivate      = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_PRIVATE)      == BST_CHECKED);
	bSmartOutput  = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_ENC_SMART)    == BST_CHECKED);
	bAbrOutput    = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_ENC_ABR)      == BST_CHECKED);
//	bNoBitRes     =!(::IsDlgButtonChecked( HwndDlg, IDC_CHECK_RESERVOIR)    == BST_CHECKED);
//	bXingFrame    = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_XINGVBR)      == BST_CHECKED);
//	bResample     = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_RESAMPLE)     == BST_CHECKED);
//	bForceChannel = (::IsDlgButtonChecked( HwndDlg, IDC_CHECK_CHANNELFORCE) == BST_CHECKED);

	AverageBitrate_Min  = SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MIN), TBM_GETPOS , NULL, NULL);
	AverageBitrate_Max  = SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_MAX), TBM_GETPOS , NULL, NULL);
	AverageBitrate_Step = SendMessage(GetDlgItem( HwndDlg, IDC_SLIDER_AVERAGE_STEP), TBM_GETPOS , NULL, NULL);

	EnableAbrOptions(HwndDlg, bAbrOutput);

my_debug.OutPut("nChannelIndex %d, bCRC %d, bCopyright %d, bOriginal %d, bPrivate %d",nChannelIndex, bCRC, bCopyright, bOriginal, bPrivate);

/*	char tmpPath[MAX_PATH];
	::GetWindowText( ::GetDlgItem( HwndDlg, IDC_EDIT_OUTPUTDIR), tmpPath, MAX_PATH);
	OutputDir = tmpPath;

	if (::IsDlgButtonChecked(HwndDlg, IDC_RADIO_BITRATE_CBR) == BST_CHECKED)
		mBRmode = BR_CBR;
	else if (::IsDlgButtonChecked(HwndDlg, IDC_RADIO_BITRATE_VBR) == BST_CHECKED)
		mBRmode = BR_VBR;
	else
		mBRmode = BR_ABR;
	
	::GetWindowText( ::GetDlgItem( HwndDlg, IDC_EDIT_AVERAGE), tmpPath, MAX_PATH);
	AverageBitrate = atoi(tmpPath);
	if (AverageBitrate < 8)
		AverageBitrate = 8;
	if (AverageBitrate > 320)
		AverageBitrate = 320;
*/
	return true;
}
/*
VBRMETHOD AEncodeProperties::GetVBRValue(DWORD & MaxBitrate, int & Quality, DWORD & AbrBitrate, BOOL & VBRHeader, const DWORD MPEG_Version) const
{
	assert((MPEG_Version == MPEG1) || (MPEG_Version == MPEG2));
	assert(nMaxBitrateIndex < sizeof(the_Bitrates));

	if (mBRmode == BR_VBR)
	{
		MaxBitrate = the_Bitrates[nM�޶����ם��M�����Y��Յ��������}��������Y��Յ����Ј舴���$�=�����՝M�����ٕɅ��	���є�����}��������ٕɅ��	���є�Ԉ舴���$�=�����՝M������M�������ɕ�������}���������M�������ɕ��������舴���$�=�����՝M�����=����ȹ�����ɔ�ѡ�}��������=����Ȥ����܈舴���(%����ɥ���ѵ��􀈈�%���ȁѵ�%l�t�%}�ѽ��ٕɅ��	���є�ѵ�$����%ѵ������$�%ѵ���􀈀��(%}�ѽ��ѡ�}��������ٕɅ��	���є�ѵ�$����%ѵ������$�$�=�����՝M�����ѵ���}�Ƞ�����(%ɕ�ɸ����������Ѐ����}���������������Ф($$�����I�����}���������I�($$�����=ɥ����������}���������=ɥ������($$�����Aɥمє�����}���������Aɥمє�($$�����M���=��������}���������M���=����($$����M���I�ѥ�5����}��������M���I�ѥ�5��$$���������������}���������������($$����ٕɅ��	���ѕ}5�������}��������ٕɅ��	���ѕ}5���($$����ٕɅ��	���ѕ}5����}��������ٕɅ��	���ѕ}5��$$����ٕɅ��	���ѕ}Mѕ������}��������ٕɅ��	���ѕ}Mѕ��($$�����9�	���̀����}���������9�	���̤($$�����	I���������}���������	I�����($$�����a���Ʌ�������}���������a���Ʌ���($$������ɍ������������}����������ɍ��������($$�����I�ͅ���������}���������I�ͅ�����($$�����������%������}���������������%����$$�����5��	���ѕ%������}���������5��	���ѕ%����$$�����5�����ѕ%������}���������5�����ѕ%����$$�����Aɕ͕�������}���������Aɕ͕�����$$����Y��Յ��������}��������Y��Յ����(��$$����ٕɅ��	���є�����}��������ٕɅ��	���є�($$�����M�������ɕ�������}���������M�������ɕ�������$$����=����ȹ�����ɔ�ѡ�}��������=����Ȥ����($$���)ٽ��������Aɽ�������������ٕ�A�Ʌ�̡���������ɥ���ѡ�}�ɥ���)�$�����Ёѡ��م�Օ́�ɽ��ѡ��ٕͅ�����������������(%��������ɕ�}��ф�1�����������ɕ}����ѥ����(%�$%Q�a��9����������($%������}��ɕ�}��ф��������������}������($%Q�a�������Ш��ɕ������􁹽����������������Р���������̈��($%�����ɕ��������U10�($%�$$%�ɕ����������ɥ���������ձЈ�ѡ�}�ɥ����$$%����Օ�ɽ�-����}�ɥ������ɕ�������$$%����ɕ�}��ф�M�ٕ��������ɕ}����ѥ����$%�%��)�������ٽ��������Aɽ����������ɥ���	����Q�a�������Ѐ��ѡ�}��б���������ɥ�����ѡ�}�ɥ��������������ѡ�}م�Ք������)�%����ѡ�}م�Ք������͔�($%ѡ�}��д����ɥ����ѡ�}�ɥ��������͔���%��͔($%ѡ�}��д����ɥ����ѡ�}�ɥ������Ք����)ٽ��������Aɽ��������ٕY��Օ�������СQ�a�������Ѐ��ѡ�}������Ф�����)�$�����Ё����ѡ����Ʌ��ѕ��ٕͅ�����ѡ�́������%Q�a�������Ѐ��ѵ���(($���	�ЁI�͕���ȁ��Ʌ��ѕ���(%ѵ��Ѐ���}������д�������������Р�	��ɕ͕���Ȉ��%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�	��ɕ͕���Ȉ��$%M���ɥ���	����ѵ��а���������9�	���̤�$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	����ѵ��а���������9�	���̤�%���($���������Ё��Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�������Ј��%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�������Ј��$%M���ɥ���	�����ѵ��а��������������Ф�$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������������Ф�%�($���M����=������Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�M������%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�M������$%M���ɥ���	�����ѵ��а��������M���=�����$%ѵ��д����ɥ�����Ʌѥ����M���I�ѥ�5��($%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������M���=�����$%ѵ��д����ɥ�����Ʌѥ����M���I�ѥ�5��(%�($���M����=������Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�	H���%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�	H���$%M���ɥ���	�����ѵ��а���������������$%ѵ��д����ɥ�����������ٕɅ��	���ѕ}5����$%ѵ��д����ɥ�������Ȱ�ٕɅ��	���ѕ}5��($%ѵ��д����ɥ�����������ٕɅ��	���ѕ}Mѕ���$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а���������������$%ѵ��д����ɥ�����������ٕɅ��	���ѕ}5����$%ѵ��д����ɥ�������Ȱ�ٕɅ��	���ѕ}5��($%ѵ��д����ɥ�����������ٕɅ��	���ѕ}Mѕ���%�($���I���Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�I���%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�I���$%M���ɥ���	�����ѵ��а��������I��$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������I��%�($���=ɥ��������Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�=ɥ��������%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�=ɥ��������$%M���ɥ���	�����ѵ��а��������=ɥ�������$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������=ɥ�������%�($���Aɥمє���Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�Aɥمє���%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�Aɥمє���$%M���ɥ���	�����ѵ��а��������Aɥمє��$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������Aɥمє��%�($����������5������Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р����������%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р����������$%ѵ��д����ɥ��������������������5���M������������%���त���$%M���ɥ���	�����ѵ��а����ɍ������ɍ���������$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%ѵ��д����ɥ��������������������5���M������������%���त���$%M���ɥ���	�����ѵ��а����ɍ������ɍ���������%���($���Aɕ͕Ё��Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�Aɕ͕Ј��%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�Aɕ͕Ј��$%ѵ��д����ɥ�������������ɕ͕����M������Aɕ͕����त�$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%ѵ��д����ɥ�������������ɕ͕����M������Aɕ͕����त�%�($���	���є���Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�����є���%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�����є���$%ѵ��д����ɥ�����������ѡ�}	���ѕ��5��	���ѕ%������$%ѵ��д����ɥ�������Ȱ�ѡ�}	���ѕ��5�����ѕ%������$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%ѵ��д����ɥ�����������ѡ�}	���ѕ��5��	���ѕ%������$%ѵ��д����ɥ�������Ȱ�ѡ�}	���ѕ��5�����ѕ%������%�($���=�����ɕ�ѽ����Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р��������%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р��������$%ѵ��д����ɥ�������Ѡ���=����Ȥ�$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%ѵ��д����ɥ�������Ѡ���=����Ȥ�%���(��($���I�ͅ���������Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�ɕͅ���������%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�ɕͅ���������$%M���ɥ���	�����ѵ��а��������I�ͅ������$%ѵ��д����ɥ������ɕĈ��ѡ�}M�������ɕ�m�M�������ɕ�������$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%M���ɥ���	�����ѵ��а��������I�ͅ������$%ѵ��д����ɥ������ɕĈ��ѡ�}M�������ɕ�m�M�������ɕ�������%�($���Y	H���Ʌ��ѕ�%ѵ��Ѐ���}������д�������������Р�Y	H���%����ѵ��Ѐ��9U10�(%�$%ѵ��Ѐ􁹕܁Q�a�������Р�Y	H���$$($%�����	I�������	I}	H�($$%ѵ��д����ɥ�����������	H���$%��͔($$%M���ɥ���	�����ѵ��а���������	I�������I}	H���($%M���ɥ���	�����ѵ��а�������Ȉ���a���Ʌ����$%ѵ��д����ɥ�������������Y��Յ�����$%ѵ��д����ɥ������ٕɅ�����ٕɅ��	���є��$%ѡ�}������д��͕���������ѵ��Ф�%�%��͔(%�$%�����	I�������	I}	H�($$%ѵ��д����ɥ�����������	H���$%��͔($$%M���ɥ���	�����ѵ��а���������	I�������I}	H���($%M���ɥ���	�����ѵ��а�������Ȉ���a���Ʌ����$%ѵ��д����ɥ�������������Y��Յ�����$%ѵ��д����ɥ������ٕɅ�����ٕɅ��	���є��%���)�)����������Aɽ�����������������������������!]9���ɕ�����������]AI4���Ʌ��������1AI4��A�Ʌ��)�%U%9P���������%���������Q}]5}=559}%���Ʌ����A�Ʌ���(%��э�����������(%�%��͔�%=,��%�$%������M��ձ��������($$���ٔͅ���Ʌ��ѕ�($%���ȁ�ɥ��m5a}AQ!t���$$����������������%ѕ�����ɕ������%}=5	=}MQQ%9L����ɥ����5a}AQ ��($%��ɥ�ј��ɥ�����ɕ�Ј�쀼����������ɕ�Ё��������́���������Ёѡ��������$$($%�����՜�=�A������5��ձ����������5��ձ�����($%�����Aɽ�����́ѵ���Aɽ�̡���5��ձ���$%�����Aɽ�����́ѵ�M�ٕ�Aɽ�̡���5��ձ������������=1($%ѵ���Aɽ�̹U���ѕY��Օɽ������ɕ������$%ѵ�M�ٕ�Aɽ�̹M������ٕ�A�Ʌ�̡�ɥ����$%ѵ�M�ٕ�Aɽ�̹A�Ʌ�����ɔ���$$������������ѡ��م�Օ́�ɽ��ѡ��1��ɔ�ѡ��ͅ����́ѡ������ٕͅ�����ѡ�������������($$�����������Ё�����ѡ���(��($%����ѵ���Aɽ�̀����M�ٕ�Aɽ�̤($%�$$%��Ёٔͅ�($$%�����ɍ����ɥ�����ɕ�Ј������($$%�$$$$����ѡ���͔���ɽ��Ёѡ����ȁ������݅���Ѽ��ٕ�ɥє�ѡ��͕�����$$$%Q!H�ѵ�M�l��t�$$$$�1���M�����=�������������%M}MQI%9}AI=5AQ}IA1}UII9P�ѵ�M������($$$%ٔͅ��=��5������	�ࠁѵ�M���5	}=-91�	}%=9EUMQ%=8����ɕ������$$%�$$%��͔($$%�$$$$����ѡ���͔���ɽ��Ёѡ����ȁ������݅���Ѽ��ٕ�ɥє�ѡ��͕�����$$$%Q!H�ѵ�M�l��t�$$$$�1���M�����=�������������%M}MQI%9}AI=5AQ}IA1}MQ%9�ѵ�M������$$$%Q!H�ѵ��l��t�$$$%��ɥ�ј�ѵ���ѵ�M���ɥ����($$$%ٔͅ��=��5������	�ࠁѵ����5	}eM9=91�	}%=9EUMQ%=8����ɕ������$$%�($$%����ٔͅ���%90�($$$%�M��ձ����􁙅�͔�$$%��͔�����ٔͅ���%9<�($$%�$$$$���ٔͅ�ѡ��م�Օ́������ɕ�М($$$%U���ѕY��Օɽ������ɕ������$$$%M�ٕY��Օ��M����-�䠉�ɕ�Ј��$$$%M������ٕ�A�Ʌ�̠��ɕ�Ј��$$%�$$%��͔($$%�$$$$������ͼ�����ٔͅ����a50($$$%U���ѕY��Օɽ������ɕ������$$$%M�ٕY��Օ��M����-��������$$%�$%���(������������=1)�����՜�=�A�������ɔ�聹������%�������I������������Ѐ�����=ɥ�����������Aɥمє������������%���ఁ�I���������а��=ɥ��������Aɥمє��)�����՜�=�A��������U���ѕY��Օɽ������($%U���ѕY��Օɽ������ɕ������)�����՜�=�A��������M�ٕY��Օ��M����-�䈤�($%M�ٕY��Օ��M����-�䠉�ɕ�Ј�쀼�������ɕ�Ё��������́�����������(��$%M�ٕA�Ʌ�̡��ɕ������(�������՜�=�A��������M������ٕ�A�Ʌ�̈��(��$%M������ٕ�A�Ʌ�̡�ɥ������$%U���ѕ��ɽ�Y��Ք���ɕ������)�����՜�=�A�������͡���ͅ٥�����($%�����M��ձ����($%�$$%I���ٕAɽ����ɕ������������Aɽ�����̵��������$$($$%����������ɕ�������Ք��$%�%�%�ɕ���(%��͔�%90�$%I���ٕAɽ����ɕ������������Aɽ�����̵��������������������������ɕ���������͔��$%�ɕ���(��%��͔�%}%9}10�%�$%=A9%195������$%���ȁ��1���ѥ��l���$%��ɥ�ј���1���ѥ�����̈�����1���ѥ������($%���͕Р����������ͥ镽���������$%������M�Ս��销��镽��������$%������ݹ�=ݹ�Ȁ���ɕ�����$%��������̀�9}%15UMQa%MP��9}9=II91%9-L��9}9	1!==,��9}aA1=IH�����$$$%��������������=��ѡ�}=�����1���ѥ���$%����������������1���ѥ���$%�����������ѕȀ�����10������}��������p�15}9�11p�10��������p���11p���������p����p���$%��������ѕ�������($%������5���������镽����1���ѥ����$%���������!������11����������쀼�����Ѽ�م����є�ѡ��10����͕�(($%��������9�����������($%M����1���ѥ�����1���ѥ����$$������ѡ�́�������������������(%�%�ɕ�����(��%��͔�%}	UQQ=9}=UQAUP�%���������M%5A1}=1H($%	I=]M%9<������$%���͕Р��������ͥ镽���������($%���ȁ��������m5a}AQ!t�($%������ݹ�=ݹ�Ȁ��ɕ�����$%���������������������������$%�����������ɽ��������������ɽ��$%������A�Ʌ���AI4��ѡ��(($$�����Ёѡ��������͕��ݥ���܁ѥѱ�($%Q!H�����l��t�$$�1���M�����=�������������%M}MQI%9}%I}M1P����������$%��������Q�ѱ������(�������	%}%Q	=`($%�����ձ���́��	%}%Q	=`����͔����	%}%Q	=`($%�����ձ���́�����������������	%}%Q	=`((�������	%}Y1%Q($%�����ձ���́��	%}Y1%Q����͔����	%}Y1%Q($%�����ձ���́�����������������	%}Y1%Q((�������	%}9]%1=MQe1($%�����ձ���́��	%}9]%1=MQe1����͔����	%}9]%1=MQe1($%�����ձ���́�����������������	%}9]%1=MQe1(($%%Q5%1%MP���ѕ���!	ɽ��������Ƞ�������(����%�����ѕ����U10�($%�$$%���ȁѵ�=�����5a}AQ!t�$$%��ɥ�ј�ѵ�=����Ȱ��̈�������ɕ�ѽ�����($$%M!���ѡɽ�%1�����ѕ��ѵ�=����Ȁ��$$%M������ɕ�ѽ���ѵ�=����Ȁ��$$$�M��������������%ѕ�����ɕ������%}%Q}=UQAUQ%H���ѵ�=����Ȥ���$$$$%��ɥ�ј�=����ȱ����������$%����͔����M%5A1}=1H($%=A9%195������($%���͕Р����������ͥ镽���������$%������M�Ս��销��镽��������$%������ݹ�=ݹ�Ȁ���ɕ�����$%��������̀�9}%15UMQa%MP��9}9=II91%9-L��9}9	1!==,��9}aA1=IH����$$$%������������������1���ѥ�������$$$%��������������������ɕ�ѽ����$%�����������ѥ���Ȁ�������ɕ�ѽ����$%�����������ѕȀ���ɕ�ѽ�p���p�����$$$%��������ѕ�������($%������5��������a}AQ ���$$$%���������!������11����������쀼�����Ѽ�م����є�ѡ��10����͕�(��$$$%��������̀�9}9	1M%i%9��9}9=I=91eIQUI8��9}!%I=91d�$%��������̀�9}9=I=91eIQUI8��9}!%I=91d��9}aA1=IH�($%Q!H�����l��t�$$�1���M�����=�������������%M}MQI%9}%I}M1P����������$%����������ѱ������($%���ٕ���9���������������������M%5A1}=1H(%�%�ɕ�����($%��͔�%}!-}9}	H�$$%��������ѥ��̡��ɕ�������%���	�ѽ�����������ɕ������%}!-}9}	H����	MQ}!-��$$%�ɕ�����%��͔�%}I%=}	%QIQ}	H�$%�����Aɽ���������������ѥ��̡��ɕ�����������Aɽ�������I}	H��$%�ɕ���(%��͔�%}I%=}	%QIQ}Y	H�$%�����Aɽ���������������ѥ��̡��ɕ�����������Aɽ�������I}Y	H��$%�ɕ���(%��͔�%}I%=}	%QIQ}	H�$%�����Aɽ���������������ѥ��̡��ɕ�����������Aɽ�������I}	H��$%�ɕ���(%��͔�%}!-}IM5A1�%�$%�����ѵ�}�I�ͅ����U͕�������	�ѽ�����������ɕ������%}!-}IM5A1����	MQ}!-��$%����ѵ�}�I�ͅ����U͕��($%�$$$������]����ܠ�����%ѕ����ɕ�����%}=5	=}M5A1ID���QIU��$%�$%��͔($%�$$$������]����ܠ�����%ѕ����ɕ�����%}=5	=}M5A1ID���1M��$%�%�%�ɕ�����(��%��͔�%}=5	=}MQQ%9L���$$$%����	9}M1!9���Q}]5}=559}5���Ʌ����A�Ʌ���($%����	9}M19=,���Q}]5}=559}5���Ʌ����A�Ʌ���($%�$$%���ȁ�ɥ��m5a}AQ!t�$$%��Ё�%���M���5������!]9��A�Ʌ����	}QUIM0��9U10��9U10��$$%M���5������!]9��A�Ʌ����	}Q1	QaP����%�ఀ�1AI4���ɥ����($$$�����Ёѡ�������������������Ѽ�ѡ����܁͕���ѕ���ѕ�($$%M������ٕ�A�Ʌ�̡�ɥ����$$%U���ѕ��ɽ�Y��Ք���ɕ������$%�$%�ɕ�����(��%��͔�%}	UQQ=9}=9%}MY�%�$$���ٔͅ�ѡ����ф����ѡ����ɕ�Ё������($%���ȁ�ɥ��m5a}AQ!t�$$����������������%ѕ�����ɕ������%}=5	=}MQQ%9L����ɥ����5a}AQ ��($%U���ѕY��Օɽ������ɕ������$%M�ٕY��Օ��M����-��������$%M������ٕ�A�Ʌ�̡�ɥ����$%U���ѕ�����̡��ɕ������$%U���ѕ��ɽ�Y��Ք���ɕ������%�%�ɕ���(%��͔�%}	UQQ=9}=9%}I95�%�$%���ȁ�ɥ��m5a}AQ!t�$$����������������%ѕ�����ɕ������%}=5	=}MQQ%9L����ɥ����5a}AQ ��($%����I������ɕ�����ɥ����($%�$$$���U���є�ѡ������́�����啐($$%U���ѕ�����̡��ɕ������$%�(%�%�ɕ���(%��͔�%}	UQQ=9}=9%}1Q�%�$%���ȁ�ɥ��m5a}AQ!t�$$����������������%ѕ�����ɕ������%}=5	=}MQQ%9L����ɥ����5a}AQ ��$$($%�������ѕ�������ɥ����($%�$$$���U���є�ѡ������́�����啐($$%U���ѕ�����̡��ɕ������$$%U���ѕ��ɽ�Y��Ք���ɕ������$%�%�%�ɕ�����(%�$(����ɕ�ɸ�1M��)����������Aɽ�������������ɕ�������������ɥ��������������}�����)�%������I���Ѐ􁙅�͔�($��������䁅���ѡ������́���ѡ��ٕͅ���������$�����Ёѡ��م�Օ́�ɽ��ѡ��ٕͅ�����������������(%��������ɕ�}��ф�1�����������ɕ}����ѥ����(%�$%Q�a��9����������($%������}��ɕ�}��ф��������������}������($%Q�a�������Ш��ɕ������􁹽����������������Р���������̈��($%�����ɕ��������ɥ���������ձЈ����U10�($%�$$%����ɥ����ɕ�������9������ɕ��������ɥ���������ձЈ��($$$������ɕ���������������ȁ�ɕ��$$%�����ɕ�������9���������($$%�$$$%�I���Ѐ����$$%�$$%��͔������ɕ�������9�������ɕ�Ј�($$%�$$$$��������ѡ���������ѡ�Ё���������Ѽ��ɕ�������($$$%Q�a�������Ш��ѕɅѕ��Ѐ��ɕ�������������������Р������������$$$%��Ё%�����$$$%ݡ������ѕɅѕ��Ѐ��U10�($$$%�$$$$%���������ɥ�����ѵ��������Ʌѕ��д��ɥ������������$$$$$���($$$$$%qѽ�������������Յ��������$$$$$��($$$$%����ѵ��������U10�($$$$%�$$$$$%����ѵ������񍽵��ɔ��ɕ�������9���������($$$$$%�$$$$$$%�ѕɅѕ��д����ɥ��������������������}������($$$$$$%�I���Ѐ����$$$$$$%�ɕ���$$$$$%�$$$$%���$$$$%%�ବ�$$$$%�ѕɅѕ��Ѐ��Ʌѕ��д���M�����������Р����������$$$%�$$%�($$%�����I���Ф($$%�$$$%�ɕ����������ɥ���������ձЈ����������}������($$$%����ɕ�}��ф�M�ٕ��������ɕ}����ѥ����$$%�$%�%�(%ɕ�ɸ��I����)�)����������Aɽ����������ѕ���������������ɥ�����������}�����)�%������I���Ѐ􁙅�͔�(%����������}��������ɕ�Ј�(%�$$��������䁅���ѡ������́���ѡ��ٕͅ���������$$�����Ёѡ��م�Օ́�ɽ��ѡ��ٕͅ�����������������($%��������ɕ�}��ф�1�����������ɕ}����ѥ����($%�$$%Q�a��9����������($$%������}��ɕ�}��ф��������������}������($$%Q�a�������Ш��ɕ������􁹽����������������Р���������̈��($$%Q�a�������Ш��ѕɅѕ��Ѐ��ɕ�������������������Р������������$$%��Ё%�����$$%ݡ������ѕɅѕ��Ѐ��U10�($$%�$$$%���������ɥ�����ѵ��������Ʌѕ��д��ɥ������������$$$$���($$$$%qѽ�������������Յ��������$$$$��($$$%����ѵ��������U10�($$$%�$$$$%����ѵ������񍽵��ɔ�������}����������($$$$%�$$$$$%�ɕ����������ٕ������ѕɅѕ��Ф�$$$$$%�I���Ѐ����$$$$$%�ɕ���$$$$%�$$$%���$$$%%�ବ�$$$%�ѕɅѕ��Ѐ��Ʌѕ��д���M�����������Р����������$$%�$%�($%�����I���Ф($%�$$%����ɕ�}��ф�M�ٕ��������ɕ}����ѥ����($$$���͕���Ё����܁����ձЁ�������耉�ɕ�Ј($$%M������ٕ�A�Ʌ�̠��ɕ�Ј��($%�%�(%ɕ�ɸ��I����)�)ٽ��������Aɽ����������ѕ�����̡�����!]9�!ݹ����)�$������U͕ȁ���������%M���5����������%ѕ���!ݹ�����%}=5	=}MQQ%9L���	}IMQ=9Q9P���9U10��9U10��($��������䁅���ѡ������́���ѡ��ٕͅ���������$�����Ёѡ��م�Օ́�ɽ��ѡ��ٕͅ�����������������(%��������ɕ�}��ф�1�����������ɕ}����ѥ����(%�$%Q�a��9����������($%������}��ɕ�}��ф��������������}������($%Q�a�������Ш��ɕ������􁹽����������������Р���������̈��($%����ɥ����ɕ��������􀈈�($%�����ɕ��������ɥ���������ձЈ����U10�($%�$$%�ɕ����������ɕ��������ɥ���������ձЈ��$%�($%Q�a�������Ш��ѕɅѕ���()�����՜�=�A����ɔ�ݔ���ɔ��(($$��������ѡ���������ѡ�Ё���������Ѽ��ɕ�������($%�ѕɅѕ��Ѐ��ɕ�������������������Р����������$%��Ё%�����$%ݡ������ѕɅѕ��Ѐ��U10�($%�$$%���������ɥ�����ѵ��������Ʌѕ��д��ɥ������������$$$���($$$%qѽ�������������Յ��������$$$��($$%����ѵ��������U10�($$%���$$$%M���5����������%ѕ���!ݹ�����%}=5	=}MQQ%9L���	}MQI%9��9U10���1AI4��ѵ��������Ƞ���$$$%����ѵ������񍽵��ɔ��ɕ�������������($$$%���$$$$%M���5����������%ѕ���!ݹ�����%}=5	=}MQQ%9L���	}MQUIM0��%�ఁ9U10��$$$$%M������ٕ�A�Ʌ�̠�ѵ�������$$$$%U���ѕ��ɽ�Y��Ք�!ݹ�����$$$%�$$%������՜�=�A���%�������%��(($$%%�ବ�$$$��������ɕ�Ё��������������������$$%�ѕɅѕ��Ѐ��Ʌѕ��д���M�����������Р����������$$%�ѕɅѕ��Ѐ�U10������՜�=�A����ѕɅѕ��Ѐ������ѕɅѕ��Ф�($%�%����)ٽ��������Aɽ����������ѕ��ѕ�̡չͥ�������Ё�����չͥ�������Ё��ఁչͥ�������Ё���������)����)ٽ��������Aɽ����������ѕ��ɽ�M����̡!]9��ݹ���������)�%U%9P�م�Օ}�����م�Օ}��ఁم�Օ}�����م�Ք�%���ȁѵ�l��(%م�Օ}��������5����������%ѕ����ݹ�����%}M1%I}YI}5%8���Q	5}QA=L��9U10��9U10��%م�Օ}����M���5����������%ѕ����ݹ�����%}M1%I}YI}5`���Q	5}QA=L��9U10��9U10��(%����م�Օ}������Օ}���%�$%M���5����������%ѕ����ݹ�����%}M1%I}YI}5%8���Q	5}MQA=L��QIU��م�Օ}���($%U���ѕ��ɽ�M����̡�ݹ�����$%ɕ�ɸ�%�(%����م�Օ}���م�Օ}����(%�$%M���5����������%ѕ����ݹ�����%}M1%I}YI}5`���Q	5}MQA=L��QIU��م�Օ}�����$%U���ѕ��ɽ�M����̡�ݹ�����$%ɕ�ɸ�%�(%��ɥ�ј�ѵ����͐��م�Օ}�����$�M��������������%ѕ����ݹ�����%}MQQ%}YI}5%9}Y1U���ѵ���$(%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}MQI95%8��QIU��م�Օ}�����(%��ɥ�ј�ѵ����͐��م�Օ}���($�M��������������%ѕ����ݹ�����%}MQQ%}YI}5a}Y1U���ѵ���$(%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}MQI95`��QIU��م�Օ}���($(%م�Օ}��������5����������%ѕ����ݹ�����%}M1%I}YI}MQ@���Q	5}QA=L��9U10��9U10��%��ɥ�ј�ѵ����͐��م�Օ}�����$�M��������������%ѕ����ݹ�����%}MQQ%}YI}MQA}Y1U���ѵ���(%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}1IQ%L��QIU�����%��ȡU%9P�����Օ}������م�Օ}�������Օ}����(%�$%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}MQQ%��������%�%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}MQ1%9M%i�����م�Օ}�����%M���5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}MQAM%i�����م�Օ}�����$(%م�Ք�����5����������%ѕ����ݹ�����%}M1%I}YI}M5A1���Q	5}QA=L��9U10��9U10��%��ɥ�ј�ѵ����͐��م�Ք��$�M��������������%ѕ����ݹ�����%}MQQ%}YI}M5A1}Y1U���ѵ����)ٽ��������Aɽ���������������ѥ��̡!]9���������������������)�$������]����ܠ�����%ѕ�����������%}M1%I}YI}5%8�����������$������]����ܠ�����%ѕ�����������%}M1%I}YI}5`�����������$������]����ܠ�����%ѕ�����������%}M1%I}YI}MQ@�����������$������]����ܠ�����%ѕ�����������%}M1%I}YI}M5A1�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}5%8�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}5`�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}MQ@�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}M5A1�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}5%9}Y1U�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}5a}Y1U�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}MQA}Y1U�����������$������]����ܠ�����%ѕ�����������%}MQQ%}YI}M5A1}Y1U������������(￿