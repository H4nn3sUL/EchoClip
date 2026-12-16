/*
 *  LAME MP3 encoder for DirectShow
 *  DirectShow filter implementation
 *
 *  Copyright (c) 2000-2005 Marie Orlova, Peter Gubanov, Vitaly Ivanov, Elecard Ltd.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include <streams.h>
#include <olectl.h>
#include <initguid.h>
//#include <olectlid.h>
#include "uids.h"
#include "iaudioprops.h"
#include "mpegac.h"
#include "resource.h"

#include "PropPage.h"
#include "PropPage_adv.h"
#include "aboutprp.h"

#include "Encoder.h"
#include "Reg.h"

#ifndef _INC_MMREG
#include <mmreg.h>
#endif

// default parameters
#define         DEFAULT_LAYER               3
#define         DEFAULT_STEREO_MODE         JOINT_STEREO
#define         DEFAULT_FORCE_MS            0
#define         DEFAULT_MODE_FIXED          0
#define         DEFAULT_ENFORCE_MIN         0
#define         DEFAULT_VOICE               0
#define         DEFAULT_KEEP_ALL_FREQ       0
#define         DEFAULT_STRICT_ISO          0
#define         DEFAULT_DISABLE_SHORT_BLOCK 0
#define         DEFAULT_XING_TAG            0
#define         DEFAULT_SAMPLE_RATE         44100
#define         DEFAULT_BITRATE             128
#define         DEFAULT_VARIABLE            0
#define         DEFAULT_CRC                 0
#define         DEFAULT_FORCE_MONO          0
#define         DEFAULT_SET_DURATION        1
#define         DEFAULT_SAMPLE_OVERLAP      1
#define         DEFAULT_COPYRIGHT           0
#define         DEFAULT_ORIGINAL            0
#define         DEFAULT_VARIABLEMIN         80
#define         DEFAULT_VARIABLEMAX         160
#define         DEFAULT_ENCODING_QUALITY    5
#define         DEFAULT_VBR_QUALITY         4
#define         DEFAULT_PES                 0

#define         DEFAULT_FILTER_MERIT        MERIT_DO_NOT_USE                // Standard compressor merit value

#define GET_DATARATE(kbps) (kbps * 1000 / 8)
#define GET_FRAMELENGTH(bitrate, sample_rate) ((WORD)(((sample_rate < 32000 ? 72000 : 144000) * (bitrate))/(sample_rate)))
#define DECLARE_PTR(type, ptr, expr) type* ptr = (type*)(expr);

// Create a list of all (or mostly all) of the encoder CBR output capabilities which
// will be parsed into a list of capabilities used by the IAMStreamConfig Interface
output_caps_t OutputCapabilities[] = 
{ // {SampleRate, BitRate}
    { 48000, 320 },{ 48000, 256 },{ 48000, 224 },{ 48000, 192 },            // MPEG 1.0 Spec @ 48KHz
    { 48000, 160 },{ 48000, 128 },{ 48000, 112 },{ 48000, 96 },
    { 48000, 80 },{ 48000, 64 },{ 48000, 56 },{ 48000, 48 },
    { 48000, 40 },{ 48000, 32 },

    { 24000, 160 },{ 24000, 144 },{ 24000, 128 },{ 24000, 112 },            // MPEG 2.0 Spec @ 24KHz
    { 24000, 96 },{ 24000, 80 },{ 24000, 64 },{ 24000, 56 },
    { 24000, 48 },{ 24000, 40 },{ 24000, 32 },{ 24000, 24 },
    { 24000, 16 },{ 24000, 8 },

    { 12000, 64 },{ 12000, 56 },{ 12000, 48 },{ 12000, 40 },                // MPEG 2.5 Spec @ 12KHz
    { 12000, 32 },{ 12000, 24 },{ 12000, 16 },{ 12000, 8 },
    // ---------------------------                                          --------------------------
    { 44100, 320 },{ 44100, 256 },{ 44100, 224 },{ 44100, 192 },            // MPEG 1.0 Spec @ 44.1KHz
    { 44100, 160 },{ 44100, 128 },{ 44100, 112 },{ 44100, 96 },
    { 44100, 80 },{ 44100, 64 },{ 44100, 56 },{ 44100, 48 },
    { 44100, 40 },{ 44100, 32 },

    { 22050, 160 },{ 22050, 144 },{ 22050, 128 },{ 22050, 112 },            // MPEG 2.0 Spec @ 22.05KHz
    { 22050, 96 },{ 22050, 80 },{ 22050, 64 },{ 22050, 56 },
    { 22050, 48 },{ 22050, 40 },{ 22050, 32 },{ 22050, 24 },
    { 22050, 16 },{ 22050, 8 },

    { 11025, 64 },{ 11025, 56 },{ 11025, 48 },{ 11025, 40 },                // MPEG 2.5 Spec @ 11.025KHz
    { 11025, 32 },{ 11025, 24 },{ 11025, 16 },{ 11025, 8 },
    // ---------------------------                                          --------------------------
    { 32000, 320 },{ 32000, 256 },{ 32000, 224 },{ 32000, 192 },            // MPEG 1.0 Spec @ 32KHz
    { 32000, 160 },{ 32000, 128 },{ 32000, 112 },{ 32000, 96 },
    { 32000, 80 },{ 32000, 64 },{ 32000, 56 },{ 32000, 48 },
    { 32000, 40 },{ 32000, 32 },

    { 16000, 160 },{ 16000, 144 },{ 16000, 128 },{ 16000, 112 },            // MPEG 2.0 Spec @ 16KHz
    { 16000, 96 },{ 16000, 80 },{ 16000, 64 },{ 16000, 56 },
    { 16000, 48 },{ 16000, 40 },{ 16000, 32 },{ 16000, 24 },
    { 16000, 16 },{ 16000, 8 },

    { 8000, 64 },{ 8000, 56 },{ 8000, 48 },{ 8000, 40 },                    // MPEG 2.5 Spec @ 8KHz
    { 8000, 32 },{ 8000, 24 },{ 8000, 16 },{ 8000, 8 }
};


/*  Registration setup stuff */
//  Setup data


AMOVIESETUP_MEDIATYPE sudMpgInputType[] =
{
    { &MEDIATYPE_Audio, &MEDIASUBTYPE_PCM }
};
AMOVIESETUP_MEDIATYPE sudMpgOutputType[] =
{
    { &MEDIATYPE_Audio, &MEDIASUBTYPE_MPEG1AudioPayload },
    { &MEDIATYPE_Audio, &MEDIASUBTYPE_MPEG2_AUDIO },
    { &MEDIATYPE_Audio, &MEDIASUBTYPE_MP3 },
    { &MEDIATYPE_Stream, &MEDIASUBTYPE_MPEG1Audio }
};

AMOVIESETUP_PIN sudMpgPins[] =
{
    { L"PCM Input",
      FALSE,                               // bRendered
      FALSE,                               // bOutput
      FALSE,                               // bZero
      FALSE,                               // bMany
      &CLSID_NULL,                         // clsConnectsToFilter
      NULL,                                // ConnectsToPin
      NUMELMS(sudMpgInputType),            // Number of media types
      sudMpgInputType
    },
    { L"MPEG Output",
      FALSE,                               // bRendered
      TRUE,                                // bOutput
      FALSE,                               // bZero
      FALSE,                               // bMany
      &CLSID_NULL,                         // clsConnectsToFilter
      NULL,                                // ConnectsToPin
      NUMELMS(sudMpgOutputType),           // Number of media types
      sudMpgOutputType
    }
};

AMOVIESETUP_FILTER sudMpgAEnc =
{
	&CLSID_LAMEDShowFilter,
    L"LAME Audio Encoder",
    DEFAULT_FILTER_MERIT,                  // Standard compressor merit value
    NUMELMS(sudMpgPins),                   // 2 pins
    sudMpgPins
};

/*****************************************************************************/
// COM Global table of objects in this dll
static WCHAR g_wszName[] = L"LAME Audio Encoder";
CFactoryTemplate g_Templates[] = 
{
  { g_wszName, &CLSID_LAMEDShowFilter, CMpegAudEnc::CreateInstance, NULL, &sudMpgAEnc },
  { L"LAME Audio Encoder Property Page", &CLSID_LAMEDShow_PropertyPage, CMpegAudEncPropertyPage::CreateInstance},
  { L"LAME Audio Encoder Property Page", &CLSID_LAMEDShow_PropertyPageAdv, CMpegAudEncPropertyPageAdv::CreateInstance},
  { L"LAME Audio Encoder About", &CLSID_LAMEDShow_About, CMAEAbout::CreateInstance}
};
// Count of objects listed in g_cTemplates
int g_cTemplates = sizeof(g_Templates) / sizeof(g_Templates[0]);



////////////////////////////////////////////
// Declare the DirectShow filter information.

// Used by IFilterMapper2() in the call to DllRegisterServer()
// to register the filter in the CLSID_AudioCompressorCategory.
REGFILTER2 rf2FilterReg = {
    1,                     // Version number.
    DEFAULT_FILTER_MERIT,  // Merit. This should match the merit specified in the AMOVIESETUP_FILTER definition
    NUMELMS(sudMpgPins),   // Number of pins.
    sudMpgPins             // Pointer to pin information.
};

STDAPI DllRegisterServer(void)
{
    HRESULT hr = AMovieDllRegisterServer2(TRUE);
    if (FAILED(hr)) {
        return hr;
    }

    IFilterMapper2 *pFM2 = NULL;
    hr = CoCreateInstance(CLSID_FilterMapper2, NULL, CLSCTX_INPROC_SERVER, IID_IFilterMapper2, (void **)&pFM2);
    if (SUCCEEDED(hr)) {
        hr = pFM2->RegisterFilter(
            CLSID_LAMEDShowFilter,           // Filter CLSID. 
            g_wszName,                       // Filter name.
            NULL,                            // Device moniker. 
            &CLSID_AudioCompressorCategory,  // Audio compressor category.
            g_wszName,                       // Instance data.
            &rf2FilterReg                    // Filter information.
            );
        pFM2->Release();
    }
    return hr;
}

STDAPI DllUnregisterServer()
{
    HRESULT hr = AMovieDllRegisterServer2(FALSE);
    if (FAILED(hr)) {
        return hr;
    }

    IFilterMapper2 *pFM2 = NULL;
    hr = CoCreateInstance(CLSID_FilterMapper2, NULL, CLSCTX_INPROC_SERVER, IID_IFilterMapper2, (void **)&pFM2);
    if (SUCCEEDED(hr)) {
        hr = pFM2->UnregisterFilter(&CLSID_AudioCompressorCategory, g_wszName, CLSID_LAMEDShowFilter);
        pFM2->Release();
    }
    return hr;
}



CUnknown *CMpegAudEnc::CreateInstance(LPUNKNOWN lpunk, HRESULT *phr) 
{
    CMpegAudEnc *punk = new CMpegAudEnc(lpunk, phr);
    if (punk == NULL) 
        *phr = E_OUTOFMEMORY;
    return punk;
}

CMpegAudEnc::CMpegAudEnc(LPUNKNOWN lpunk, HRESULT *phr)
 :  CTransformFilter(NAME("LAME Audio Encoder"), lpunk, CLSID_LAMEDShowFilter),
    CPersistStream(lpunk, phr)
{
    // ENCODER OUTPUT PIN
    // Override the output pin with our own which will implement the IAMStreamConfig Interface
    CTransformOutputPin *pOut = new CMpegAudEncOutPin( this, phr );
    if (pOut == NULL) {
        *phr = E_OUTOFMEMORY;
        return;
    }
    else if (FAILED(*phr)) {             // A failed return code should delete the object
        delete pOut;
        return;
    }
    m_pOutput = pOut;

    // ENCODER INPUT PIN
    // Since we've created our own output pin we must also create
    // the input pin ourselves because the CTransformFilter base class 
    // will create an extra output pin if the input pin wasn't created.        
    CTransformInputPin *pIn = new CTransformInputPin(NAME("LameEncoderInputPin"),
                                                     this,              // Owner filter
                                                     phr,               // Result code
                                                     L"Input");         // Pin name

    if (pIn == NULL) {
        *phr = E_OUTOFMEMORY;
        return;
    }
    else if (FAILED(*phr)) {             // A failed return code should delete the object
        delete pIn;
        return;
    }
    m_pInput = pIn;


    MPEG_ENCODER_CONFIG mec;
    ReadPresetSettings(&mec);
    m_Encoder.SetOutputType(mec);

    m_CapsNum = 0;
    m_hasFinished = TRUE;
    m_bStreamOutput = FALSE;
    m_currentMediaTypeIndex = 0;
}

CMpegAudEnc::~CMpegAudEnc(void)
{
}

LPAMOVIESETUP_FILTER CMpegAudEnc::GetSetupData()
{
    return &sudMpgAEnc;
}


HRESULT CMpegAudEnc::Receive(IMediaSample * pSample)
{
    CAutoLock lock(&m_cs);

    if (!pSample)
        return S_OK;

    BYTE * pSourceBuffer = NULL;

    if (pSample->GetPointer(&pSourceBuffer) != S_OK || !pSourceBuffer)
        return S_OK;

    long sample_size = pSample->GetActualDataLength();

    REFERENCE_TIME rtStart, rtStop;
    BOOL gotValidTime = (pSample->GetTime(&rtStart, &rtStop) != VFW_E_SAMPLE_TIME_NOT_SET);

    if (sample_size <= 0 || pSourceBuffer == NULL || m_hasFinished || (gotValidTime && rtStart < 0))
        return S_OK;

    if (gotValidTime)
    {
        if (m_rtStreamTime < 0)
        {
            m_rtStreamTime = rtStart;
            m_rtEstimated = rtStart;
        }
        else
        {
            resync_point_t * sync = m_sync + m_sync_in_idx;

            if (sync->applied)
            {
                REFERENCE_TIME rtGap = rtStart - m_rtEstimated;

                // if old sync data is applied and gap is greater than 1 ms
                // then make a new synchronization point
                if (rtGap > 10000 || (m_allowOverlap && rtGap < -10000))
                {
                    sync->sample    = m_samplesIn;
                    sync->delta     = rtGap;
                    sync->applied   = FALSE;

                    m_rtEstimated  += sync->delta;

                    if (m_sync_in_idx < (RESYNC_COUNT - 1))
                        m_sync_in_idx++;
                    else
                        m_sync_in_idx = 0;
                }
            }
        }
    }

    m_rtEstimated   += (LONGLONG)(m_bytesToDuration * sample_size);
    m_samplesIn     += sample_size / m_bytesPerSample;

    while (sample_size > 0)
    {
        int bytes_processed = m_Encoder.Encode((short *)pSourceBuffer, sample_size);

        if (bytes_processed <= 0)
            return S_OK;

        FlushEncodedSamples();

        sample_size     -= bytes_processed;
        pSourceBuffer   += bytes_processed;
    }

    return S_OK;
}




HRESULT CMpegAudEnc::FlushEncodedSamples()
{
    IMediaSample * pOutSample = NULL;
    BYTE * pDst = NULL;

	if(m_bStreamOutput)
	{
		HRESULT hr = S_OK;
		const unsigned char *   pblock      = NULL;
		int iBufferSize;
		int iBlockLength = m_Encoder.GetBlockAligned(&pblock, &iBufferSize, m_cbStreamAlignment);
		
		if(!iBlockLength)
			return S_OK;

		hr = m_pOutput->GetDeliveryBuffer(&pOutSample, NULL, NULL, 0);
		if (hr == S_OK && pOutSample)
		{
			hr = pOutSample->GetPointer(&pDst);
			if (hr == S_OK && pDst)
			{
				CopyMemory(pDst, pblock, iBlockLength);
				REFERENCE_TIME rtEndPos = m_rtBytePos + iBufferSize;
				EXECUTE_ASSERT(S_OK == pOutSample->SetTime(&m_rtBytePos, &rtEndPos));
				pOutSample->SetActualDataLength(iBufferSize);
				m_rtBytePos += iBlockLength;
				m_pOutput->Deliver(pOutSample);
			}

			pOutSample->Release();
		}
		return S_OK;
	}

    if (m_rtStreamTime < 0)
        m_rtStreamTime = 0;

    while (1)
    {
        const unsigned char *   pframe      = NULL;
        int                     frame_size  = m_Encoder.GetFrame(&pframe);

        if (frame_size <= 0 || !pframe)
            break;

        if (!m_sync[m_sync_out_idx].applied && m_sync[m_sync_out_idx].sample <= m_samplesOut)
        {
            m_rtStreamTime += m_sync[m_sync_out_idx].delta;
            m_sync[m_sync_out_idx].applied = TRUE;

            if (m_sync_out_idx < (RESYNC_COUNT - 1))
                m_sync_out_idx++;
            else
                m_sync_out_idx = 0;
        }

        REFERENCE_TIME rtStart = m_rtStreamTime;
        REFERENCE_TIME rtStop = rtStart + m_rtFrameTime;

		HRESULT hr = S_OK;
		
		hr = m_pOutput->GetDeliveryBuffer(&pOutSample, NULL, NULL, 0);
		if (hr == S_OK && pOutSample)
		{
			hr = pOutSample->GetPointer(&pDst);
			if (hr == S_OK && pDst)
			{
				CopyMemory(pDst, pframe, frame_size);
				pOutSample->SetActualDataLength(frame_size);
			
				pOutSample->SetSyncPoint(TRUE);
				pOutSample->SetTime(&rtStart, m_setDuration ? &rtStop : NULL);
			

				m_pOutput->Deliver(pOutSample);
			}

			pOutSample->Release();
		}
	

        m_samplesOut += m_samplesPerFrame;
        m_rtStreamTime = rtStop;
    }

    return S_OK;
}


////////////////////////////////////////////////////////////////////////////
//  StartStreaming - prepare to receive new data
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::StartStreaming()
{
    WAVEFORMATEX * pwfxIn  = (WAVEFORMATEX *) m_pInput->CurrentMediaType().Format();

    m_bytesPerSample    = pwfxIn->nChannels * sizeof(short);
	DWORD dwOutSampleRate;
	if(MEDIATYPE_Stream == m_pOutput->CurrentMediaType().majortype)
	{
		MPEG_ENCODER_CONFIG mcfg;
		if(FAILED(m_Encoder.GetOutputType(&mcfg)))
			return E_FAIL;
		
		dwOutSampleRate = mcfg.dwSampleRate;
	}
	else
	{
		dwOutSampleRate = ((WAVEFORMATEX *) m_pOutput->CurrentMediaType().Format())->nSamplesPerSec;
	}
	m_samplesPerFrame   = (dwOutSampleRate >= 32000) ? 1152 : 576;

    m_rtFrameTime = MulDiv(10000000, m_samplesPerFrame, dwOutSampleRate);

    m_samplesIn = m_samplesOut = 0;
    m_rtStreamTime = -1;
	m_rtBytePos = 0;

    // initialize encoder
    m_Encoder.Init();

    m_hasFinished   = FALSE;

    for (int i = 0; i < RESYNC_COUNT; i++)
    {
        m_sync[i].sample   = 0;
        m_sync[i].delta    = 0;
        m_sync[i].applied  = TRUE;
    }

    m_sync_in_idx = 0;
    m_sync_out_idx = 0;

    get_SetDuration(&m_setDuration);
    get_SampleOverlap(&m_allowOverlap);

	return S_OK;
}


HRESULT CMpegAudEnc::StopStreaming()
{
	IStream *pStream = NULL;
	if(m_bStreamOutput && m_pOutput->IsConnected() != FALSE)
	{
		IPin * pDwnstrmInputPin = m_pOutput->GetConnected();
		if(pDwnstrmInputPin && FAILED(pDwnstrmInputPin->QueryInterface(IID_IStream, (LPVOID*)(&pStream))))
		{
			pStream = NULL;
		}
	}
	

	m_Encoder.Close(pStream);

	if(pStream)
		pStream->Release();

    return S_OK;
}


////////////////////////////////////////////////////////////////////////////
//  EndOfStream - stop data processing 
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::EndOfStream()
{
    CAutoLock lock(&m_cs);

    // Flush data
    m_Encoder.Finish();
    FlushEncodedSamples();

	IStream *pStream = NULL;
    if(m_bStreamOutput && m_pOutput->IsConnected() != FALSE)
	{
		IPin * pDwnstrmInputPin = m_pOutput->GetConnected();
		if(pDwnstrmInputPin)
		{
			if(FAILED(pDwnstrmInputPin->QueryInterface(IID_IStream, (LPVOID*)(&pStream))))
			{
				pStream = NULL;	
			}
		}
	}

	if(pStream)
	{
		ULARGE_INTEGER size;
		size.QuadPart = m_rtBytePos;
		pStream->SetSize(size);	
	}

	m_Encoder.Close(pStream);

	if(pStream)
		pStream->Release();

    m_hasFinished = TRUE;

    return CTransformFilter::EndOfStream();
}


////////////////////////////////////////////////////////////////////////////
//  BeginFlush  - stop data processing 
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::BeginFlush()
{
    HRESULT hr = CTransformFilter::BeginFlush();

    if (SUCCEEDED(hr))
    {
        CAutoLock lock(&m_cs);

        DWORD dwDstSize = 0;

        // Flush data
        m_Encoder.Finish();
        FlushEncodedSamples();

		IStream *pStream = NULL;
		if(m_bStreamOutput && m_pOutput->IsConnected() != FALSE)
		{
			IPin * pDwnstrmInputPin = m_pOutput->GetConnected();
			if(pDwnstrmInputPin && SUCCEEDED(pDwnstrmInputPin->QueryInterface(IID_IStream, (LPVOID*)(&pStream))))
			{
				ULARGE_INTEGER size;
				size.QuadPart = m_rtBytePos;
				pStream->SetSize(size);	
				pStream->Release();
			}
		}
	    m_rtStreamTime = -1;
		m_rtBytePos = 0;
    }

    return hr;
}



////////////////////////////////////////////////////////////////////////////
//	SetMediaType - called when filters are connecting
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::SetMediaType(PIN_DIRECTION direction, const CMediaType * pmt)
{
    HRESULT hr = S_OK;

    if (direction == PINDIR_INPUT)
    {
		if (*pmt->FormatType() != FORMAT_WaveFormatEx)
        return VFW_E_INVALIDMEDIATYPE;

		if (pmt->FormatLength() < sizeof(WAVEFORMATEX))
			return VFW_E_INVALIDMEDIATYPE;

        DbgLog((LOG_TRACE,1,TEXT("CMpegAudEnc::SetMediaType(), direction = PINDIR_INPUT")));

        // Pass input media type to encoder
        m_Encoder.SetInputType((LPWAVEFORMATEX)pmt->Format());

        WAVEFORMATEX * pwfx = (WAVEFORMATEX *)pmt->Format();

        if (pwfx)
            m_bytesToDuration = (float)1.e7 / (float)(pwfx->nChannels * sizeof(short) * pwfx->nSamplesPerSec);
        else
            m_bytesToDuration = 0.0;

        // Parse the encoder output capabilities into the subset of capabilities that are supported 
        // for the current input format. This listing will be utilized by the IAMStreamConfig Interface.
        LoadOutputCapabilities(pwfx->nSamplesPerSec);

        Reconnect();
    }
    else if (direction == PINDIR_OUTPUT)
    {
        // Before we set the output type, we might need to reconnect 
        // the input pin with a new type.
        if (m_pInput && m_pInput->IsConnected()) 
        {
            // Check if the current input type is compatible.
            hr = CheckTransform(&m_pInput->CurrentMediaType(), &m_pOutput->CurrentMediaType());
            if (FAILED(hr)) {
                // We need to reconnect the input pin. 
                // Note: The CheckMediaType method has already called QueryAccept on the upstream filter. 
                hr = m_pGraph->Reconnect(m_pInput);
                return hr;
            }
        }

//        WAVEFORMATEX wfIn;
//        m_Encoder.GetInputType(&wfIn);

//        if (wfIn.nSamplesPerSec %
//            ((LPWAVEFORMATEX)pmt->Format())->nSamplesPerSec != 0)
//            return VFW_E_TYPE_NOT_ACCEPTED;
    }

    return hr;
}

////////////////////////////////////////////////////////////////////////////
// CheckInputType - check if you can support mtIn
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::CheckInputType(const CMediaType* mtIn)
{
    if (*mtIn->Type() == MEDIATYPE_Audio && *mtIn->FormatType() == FORMAT_WaveFormatEx)
        if (mtIn->FormatLength() >= sizeof(WAVEFORMATEX))
            if (mtIn->IsTemporalCompressed() == FALSE)
                return m_Encoder.SetInputType((LPWAVEFORMATEX)mtIn->Format(), true);

    return E_INVALIDARG;
}

////////////////////////////////////////////////////////////////////////////
// CheckTransform - checks if we can support the transform from this input to this output
////////////////////////////////////////////////////////////////////////////
HRESULT CMpegAudEnc::CheckTransform(const CMediaType* mtIn, const CMediaType* mtOut)
{
	if(MEDIATYPE_Stream != mtOut->majortype)
	{
		if (*mtOut->FormatType() != FORMAT_WaveFormatEx)
			return VFW_E_INVALIDMEDIATYPE;

		if (mtOut->FormatLength() < sizeof(WAVEFORMATEX))
			return VFW_E_INVALIDMEDIATYPE;

		MPEG_ENCODER_CONFIG	mec;
		if(FAILED(m_Encoder.GetOutputType(&mec)))
			return S_OK;

		if (((LPWAVEFORMATEX)mtIn->Format())->nSamplesPerSec % mec.dwSampleRate != 0)
			return S_OK;

		if (mec.dwSampleRate != ((LPWAVEFORMATEX)mtOut->Format())->nSample띸￾�z{���q�^￿�r�����Tu���U%��d�r�3���V��W"�WD�GWEG�R�f�2����2���v����Gtf�s���V��W"�WD�GWEG�R��2���F&t�r���u�$4R��DU�B�'6WE�&�v����r�VB�"��Gtf�r����&WGW&�5����Р�5DD�D����4�VtVDV���vWE���&�v�Df�r�Et�B�Gtf�r�����Tu���U%��d�r�3���V��W"�WD�GWEG�R�f�2����Gtf�r��2�6��&�v�C��F&t�r���u�$4R��DU�B�&vWE���&�v�Df�r�VB"���Gtf�r����&WGW&�5����Р�5DD�D����4�VtVDV���6WE���&�v�Df�r�Et�BGtf�r�����Tu���U%��d�r�3���V��W"�WD�GWEG�R�f�2����2�6��&�v�B�Gtf�s���V��W"�WD�GWEG�R��2���F&t�r���u�$4R��DU�B�'6WE���&�v�Df�r�VB�"��Gtf�r����&WGW&�5����Р�5DD�D����4�VtVDV���vWE��Tf��VB�Et�B�Gt�FTf��VB�����Tu���U%��d�r�3���V��W"�WD�GWEG�R�f�2����Gt�FTf��VB��2�t�FTf��VC��F&t�r���u�$4R��DU�B�&vWE��Tf��VB�VB"���Gt�FTf��VB����&WGW&�5����Р�5DD�D����4�VtVDV���6WE��Tf��VB�Et�BGt�FTf��VB�����Tu���U%��d�r�3���V��W"�WD�GWEG�R�f�2����2�t�FTf��VB�Gt�FTf��VC���V��W"�WD�GWEG�R��2���F&t�r���u�$4R��DU�B�'6WE��Tf��VB�VB�"��Gt�FTf��VB����&WGW&�5����Р�5DD�D����4�VtVDV���vWE�&�FW$&�6�6��R�%�DR�4&�6��Et�B�Gu6��R����F&t�r���u�$4R��DU�B�&vWE�&�FW$&�6�6��R�VBVB"���4&�6���Gu6��R������b�4&�6��������b��Gu6��R�6��V���Tu���U%��d�r�����V��W"�WD�GWEG�R���Tu���U%��d�r��4&�6����&WGW&�5����ТV�R���Gu6��R�6��V���Tu���U%��d�r���&WGW&�U��ð�ТТV�R�b�Gu6��R�������Gu6��R�6��V���Tu���U%��d�r���&WGW&�5����Р�&WGW&�U��ð�Р�5DD�D����4�VtVDV���6WE�&�FW$&�6�6��R�%�DR�4&�6��Et�BGu6��R����F&t�r���u�$4R��DU�B�&vWE�&�FW$&�6�6��R�VB�VB�"���4&�6��Gu6��R�����b�6��V���Tu���U%��d�r��Gu6��R����V��W"�WD�GWEG�R����Tu���U%��d�r��4&�6����&WGW&�5����ТV�R&WGW&�U��ò �Р��5DD�D����4�VtVDV���FVfV�VF����W%&�W'F�W2�����F&t�r���u�$4R��DU�B�$FVfV�VF����W%&�W'F�W2��"�������$U5T��"���WEG�TFVf��B�����b�d��B��"���&WGW&��#���Et�BGu6�&6U6��&FS��vWE��&6U6��&FR�fGu6�&6U6��&FR����6WE�U4�GWDV�&�B�DTdT��U2���6WE�Tt��W"�DTdT���U"����6WE��G&FR�DTdT���E$DR���6WE�&�&��d�R���6WE�&�&�֖�TdT��$�$�Ԕ⓰�6WE�&�&����DTdT��$�$������6WE�VƗG��DTdT�������TĕE����6WE�&�&��DTdT��%%�TĕE�����6WE���&FR�Gu6�&6U6��&FR���6WE�$4f�r�DTdT��$2���6WE��6T���DTdT���4U��򓰢6WE�WDGW&F���DTdT��UE�U$D�����6WE����W&��DTdT�����dU$����6WE�&�v����r�DTdT��$�t����6WE���&�v�Df�r�DTdT����$�t�B����6WE���6Ud%&֖�TdT����4U��⓰�6WE��T�FR�DTdT���R���6WE�W�g&W�DTdT��U���$U���6WE�G&�7D�4�TdT��E$�5E�򓰢6WE����D&�6��DTdT���4$����E��4����6WE�uFr�DTdT��u�r���6WE��6T��DTdT���4U�2���6WE���V��R�DTdT��DU$T��DR���6WE��Tf��VB�DTdT���U���TB����&WGW&�5����Р�5DD�D����4�VtVDV����DVF����W%&�W'F�W4g&�&Vv�7G'������F&t�r���u�$4R��DU�B�$�DVF����W%&�W'F�W4g&�&Vv�7G'���"�������Tu���U%��d�r�3��&VE&W6WE6WGF��2�f�2����b��V��W"�WD�GWEG�R��2��5��R��&WGW&�5��S��&WGW&�5����Р�5DD�D����4�VtVDV���6fTVF����W%&�W'F�W5F�Vv�7G'������F&t�r���u�$4R��DU�B�%6fTVF����W%&�W'F�W5F�Vv�7G'���"���������5&Vt�W�&�����Tu���U%��d�r�3���b��V��W"�WD�GWEG�R�f�2��5��R��&WGW&�U��ð���b�&��&VFR���U��U%$T��4U"��U������U"�����&��WDEt�B�d�U��E$DR��2�t&�G&FR���&��WDEt�B�d�U�$�$���2��&�&����&��WDEt�B�d�U�$�$�Ԕ��2�uf&�&�֖⓰�&��WDEt�B�d�U�$�$�����2�uf&�&������&��WDEt�B�d�U�TĕE���2�uVƗG����&��WDEt�B�d�U�%%�TĕE���2�ud%'����&��WDEt�B�d�U�$2��2�5$5&�V7B���&��WDEt�B�d�U��4U����2�f�6T�����&��WDEt�B�d�U�UE�U$D����2�6WDGW&F�����&��WDEt�B�d�U����dU$���2�6���W&����&��WDEt�B�d�U�U2��2�uU2���&��WDEt�B�d�U���$�t�B��2�6��&�v�B���&��WDEt�B�d�U�$�t����2���v����&��WDEt�B�d�U����DR��2�u6��&FR����&��WDEt�B�d�U�DU$T��DR��2���FR���&��WDEt�B�d�U��4U�2��2�tf�6T����&��WDEt�B�d�U�u�r��2�u���Fr���&��WDEt�B�d�U��4$����E��4���2�t�6��D&�6����&��WDEt�B�d�U�E$�5E���2�u7G&�7D�4򓰢&��WDEt�B�d�U�U���$U��2�t�VW�g&W���&��WDEt�B�d�U��R��2�uf�T�FR���&��WDEt�B�d�U���4U����2�tV��6Ud%&֖⓰�&��WDEt�B�d�U��U���TB��2�t�FTf��VB����&���6R����Р��&V6��7Bf��W"w&��&V6��7B�����&WGW&�5����Р�5DD�D����4�VtVDV�����WEG�TFVf��B�����tdTd��DU�vc���b�d��B��V��W"�WD��WEG�R�gvb������F&t�r���u�$4R��DU�B�"��WEG�TFVf��B��"�����&WGW&�U��ð�Р�F&t�r���u�$4R��DU�B�$��WEG�TFVf��B��"�����&WGW&�5����Р��5DD�D����4�VtVDV���ǔ6��W2�����&WGW&�&V6��7B����Р����5W'6�7E7G&V�7GVf`�����v�B�2�"6�72�C�DD�D����4�VtVDV���vWD6�74�B�4��B�6��B����6�V6��FW"�6��B�U��DU"����6��B�4��E��E6��f��W#��&WGW&�5����Р��$U5T�4�VtVDV���w&�FUF�G&V҄�7G&V��7G&VҐ���F&t�r���u�$4R��U�B�%w&�FUF�G&V҂�"��������Tu���U%��d�r�3�����b��V��W"�WD�GWEG�R�f�2��5��R����&WGW&�U��ð��&WGW&�7G&V��&�FR�f�2�6��V���2�����Р���v�BFWf�6R6���vRW6S�W6VBF�&R�&VFR�$bf��F�BvP��&R�अ$U5T�4�VtVDV���&VDg&�7G&V҄�7G&V��7G&VҐ�����Tu���U%��d�r�3����$U5T��"�7G&V��VB�f�2�6��V���2������b�d��B��"���&WGW&��#�����b��V��W"�WD�GWEG�R��2��5��R����&WGW&�5��S���F&t�r���u�$4R��U�B�%&VDg&�7G&V҂�7V66VVFVB"�������"�5����&WGW&��#��Р��������2�"FF�B4�VtVDV���6��T�������&WGW&�6��V���Tu���U%��d�r���Р��������������������������������������������4�VtVDV��E���2F�R�R��ǒ�GWB���4�VtVDV� �� ���������������������������������������4�VtVDV��E�㣤4�VtVDV��E��4�VtVDV��f��W"��$U5T���"���5G&�f��WGWE�����$��V��W$�GWE����f��W"��"���GWE�"����f��W"�f��W"�����6WDf��B�d�S��Р�4�VtVDV��E�㣧��VtVDV��E�ₐ������5DD�D����4�VtVDV��E�㣤��V�vF��VW'���W&f6R�$Td��B&��B�f���b�����b�&��B���E��G&V��f�r���6�V6��FW"�b�U��DU"���&WGW&�vWD��W&f6R����G&V��f�r���F��2��b���Т&WGW&�4&6T�GWE�㣤��V�vF��VW'���W&f6R�&��B�b���Р�����������������������������������������F��2�26�VBgFW"F�R�GWBf��B�2&VV��v��FVB���v��WFFRF�R��V��W"6WGF��26�F�B�B�F6�W2F�P��6WGF��27V6�f�VB��F�R�F�G�R7G'V7GW&R��������������������������������������U5T�4�VtVDV��E�㣥6WD�F�G�R�6�7B4�F�G�R�������&WG&�WfRF�R7W'&V���V��W"6�f�wW&F����Tu���U%��d�r�3���f��W"��V��W"�WD�GWEG�R�f�2�������FR�bvR&RW6��F�R�D�E�U�G&V��GWBG�P��f��W"��%7G&V�WGWB�������G�R��D�E�U�G&Vғ����b������G�R��D�E�U�G&VҒ���WFFRF�RV��W"6�f�wW&F��W6��F�R6WGF��2F�BvW&P��66�VB��F�R4�VtVDV��E�㣤vWD�F�G�R��6���2�u6��&FR��7W'&V��GWDf��B�6��&FS���2�t&�G&FR��7W'&V��GWDf��B�&�E&FS���2���FR��7W'&V��GWDf��B���FS��ТV�R���WFFRF�RV��W"6�f�wW&F��F�&V7FǒW6��F�Rf�W0��76VBf�F�R4�F�G�R7G'V7GW&R� ��Tt��U#5tdTd��B�f����Tt��U#5tdTd��B����f��B�����2�u6��&FR�f��vg��6��5W%6V3���2�t&�G&FR�f��vg��ft'�FW5W%6V2�������b�f��vg��6��V�����2���FR����ТV�R�b�f��vg��6��V��"bb�2���FR���bb�2�f�6T�����2���FR�5DU$T�ТТ�f��W"��V��W"�WD�GWEG�R��2������r6�f�wW&RF��2�F�G�R�F�R�GWB���$U5T��"�5G&�f��WGWE�㣥6WD�F�G�R�����&WGW&��#��Р�����������������������������������������&WG&�WfRF�Rf&��2�F�G�W2F�B�F6�F�RGfW'F�6VBf��G0��7W�FVB�F�R�GWB���6�f�wW&R���D���R�GWB ��7G'V7GW&RF�B�2&6VB�F�R6V�7FVBf��B��������������������������������������U5T�4�VtVDV��E�㣤vWD�F�G�R������F���4�F�G�R�������b����F����&WGW&�U�dĔD$s�����b���F��WV��W&�F�V�vR��2&WGW&�F�R7W'&V�ǒ6�f�wW&VB�F�G�R ��b����F�������������&WGW&�5����Р�7v�F6�����F������66R������6WEG�R�d�D�E�U�VF�򓰢��6WE7V'G�R�d�D�5T%E�U�2���'&V���Т66R#������6WEG�R�d�D�E�U�G&Vғ����6WE7V'G�R�d�D�5T%E�U�TsVF�򓰢��6WDf��EG�R�duT�E�T����'&V���Т66R3����F�R�7B66RF�BvRWf�FR�2F�R�Ts%�U2f��B�'WB�bF�R ��V��W"�6�B6�f�wW&VBf��BF�V��W7B&WGW&�deu����$U�T���b��f��W"��V��W"�U2����&WGW&�deu����$U�T��Р���6WEG�R�d�D�E�U�Ts%�U2�����6WE7V'G�R�d�D�5T%E�U�Ts%�TD�򓰢'&V���ТFVfV���&WGW&�deu����$U�T���Р����GWB6&�ƗF�W2&RFWV�V��F�R��WB6���W&R�B�26��7FV@��b��f��W"����WB��46��7FVB�������6WDf��EG�R�dd��E��R���&WGW&��U%$���Р�����FRF�R7W'&V��F�G�R��W�f�&V6���4�VtVDV���&V6��7B����f��W"��7W'&V��F�G�T��W�����F������6�f�wW&RF�R&V���r��D���R&�FW'2W6��F�R66�VBV��W"6WGF��2��6��R�D�E�U�G&V�F�6�B�fRf��B&�6�F�R7W'&V�6WGF��2 ��f�4��T��DR�$�E$DR�4��$DR&R66�VB���7W'&V��GWDf��Bf�W6P��v�V�vR6WGWF�R��V��W"��F�R6�F�4�VtVDV��E�㣥6WD�F�G�R����Tu���U%��d�r�3���f��W"��V��W"�WD�GWEG�R�f�2���&WG&�WfRF�R7W'&V�V��W"6�f�p��tdTd��DU�vc��&WG&�WfRF�R��WB6�f�wW&F����f��W"��V��W"�WD��WEG�R�gvb�����W6RF�R7W'&V�V��W"6��&FRV�W72�B�6�B�GV�2�F�R��WB&FP��b��vb�6��5W%6V2R�2�u6��&FR���� ��7W'&V��GWDf��B�6��&FR��2�u6��&FS��ТV�R���7W'&V��GWDf��B�6��&FR�vb�6��5W%6V3��Р��6V�7BF�R�GWB6��V�6�f�r&6VB�F�RV��W"6�f�r���WB6��V�6����7W'&V��GWDf��B���FR��2���FS��7v�F6��vb�6��V���FWFW&֖��bvR�VBF��W"6��FR&6VBW�F�R6��V�6���f�6T��f�r ���66R�����7W'&V��GWDf��B���FR�����'&V���Т66R#�����b��2���FR���bb�2�f�6T�����7W'&V��GWDf��B���FR�5DU$T�ТV�R�b��2�f�6T�����7W'&V��GWDf��B���FR����Т'&V���ТР��6V�7BF�RV��W"&�B&FR���d%"�FRvR6WBF�RFF&FR&�FW ���F�RtdU���E�Tt��U#27G'V7GW&RF�F�R֖�V�d%"f�P��7W'&V��GWDf��B�&�E&FR���2��&�&��f'%�fb���2�t&�G&FR��2�uf&�&�֖㰠��b������G�R��D�E�U�G&VҒ&WGW&��U%$����gW'F�W"6�f�r&WV�&VBf��D�E�U�G&VР����r6�f�wW&RF�R&V���W"�F�RtdU���E�Tt��U#2f��B&�6�����G2&V���D���R7G'V7GW&P�DT4�$U�E"��Tt��U#5tdTd��B��7wff������f��D'VffW"�6��V���Tt��U#5tdTd��B������W&�V�'���7wff��6��V���Tt��U#5tdTd��B������7wff��vg��f��EFr�tdU���E�Tt��U#3���7wff��vg��6��V����7W'&V��GWDf��B���FR������#���7wff��vg��6��5W%6V2��7W'&V��GWDf��B�6��&FS���7wff��vg��ft'�FW5W%6V2�tUE�D$DR��7W'&V��GWDf��B�&�E&FR����7wff��vg��&�6�Ɩv�����7wff��vg��&�G5W%6������7wff��vg��%6��R�6��V���Tt��U#5tdTd��B��6��V��tdTd��DU������7wff��t�B��Tt��U#5��Ts���7wff��fGtf�w2��Tt��U#5��u�DD�����7wff����6�6��R�tUE�$���D���7W'&V��GWDf��B�&�E&FR��7wff��vg��6��5W%6V2����7wff���&�5W$&�6�����7wff����V4FV��������6WEFV����&W76���d�R�����6WE6��6��R��E�TddU%���R�����6WDf��B���%�DR��7wff��6��V���Tt��U#5tdTd��B������6WDf��EG�R�dd��E�fTf��DW�����&WGW&��U%$���Р�����������������������������������������F��2�F���26�VBF�6VR�bv�fV��GWBf��B�27W�FV@����������������������������������������$U5T�4�VtVDV��E�㣤6�V6��F�G�R�6�7B4�F�G�R���B�����f���bF�R��WB���2�B6��7FVB��b��f��W"����WB��46��7FVB�����&WGW&�deu������5DTC��Р��&V�V7B��F�G�W2F�BvR��r��Gf�R�" ��f��W"6��W6R��b���B����G�R��D�E�U�VF��bb��B����G�R��D�E�U�G&VҒ�&WGW&�5��S�Р���b6WDf��Bv2&Wf��6ǒ6�VB�6�V6�v�WF�W"��BW�7Fǒ ���F6�W2F�Rf��BF�Bv27V6�f�VB��6WDf��B��&WGW&�5���bF�W��F6���deu��dĔD�D�E�R��W'v�6R␢�b��6WDf��B����b����B�����&WGW&�deu��dĔD�D�E�S�ТV�R�&WGW&�5���ТР���rF�F�R�&��6�V6�f�F��2�F�G�R��$U5T��#���"��f��W"�6�V6�G&�f���f�f��W"����WB�7W'&V��F�G�R����F�R��WBG�R���B���F�R&��VB�GWBG�Rࠢ�b��"�5�����&WGW&�5����F��2f��B�26�F�&�v�F�F�R7W'&V���WBG�R�Т ��F��2f��B�2�B6�F�&�v�F�F�R7W'&V���WBG�R�����&RvR6�&V6��7BF�R��WB��v�F��r��WBG�R� ��V��&FRF�RW7G&V�f��W"w2&VfW'&VB�GWBG�W2�� ��6VR�b�R�F�V�v��v���4�F�G�R��V�Ӱ�$��df���d�S���V��VF�G�W2�V�Ӱ��"��f��W"����WB�vWD6��7FVB���V��VF�G�W2�gV�ғ���b��"�5�����&WGW&�U��ð�Р�v�����"�V���W�B�����D���R���g�V�������"�5�������6�V6�F��2��WBG�Rv��BF�R&��VB�GWBG�R��"��f��W"�6�V6�G&�f�҇�V����B����b��"�5�����FV�FT�F�G�R��V�ғ��6�F��S��G'�F�R��B�R�Р��F��2��WBG�R�2�6�&�6��FFR�'WB�vR�fRF���P��7W&RF�BF�RW7G&V�f��W"6�7v�F6�F�F��2G�R���"��f��W"����WB�vWD6��7FVB���VW'�66WB��V�ғ���b��"�5������F�RW7G&V�f��W"v���B7v�F6�F�F��2G�R�FV�FT�F�G�R��V�ғ��6�F��S��G'�F�R��B�R�Тdf���E%TS��FV�FT�F�G�R��V�ғ��'&V���ТV���V�6R������b�df������F��2�GWBG�R�2�'WB�bvR&R6�VBF�W6R�B�vRv�����VBF�&V6��7B�"��WB���6VR6WDf��B�&V�r␢&WGW&�5����ТV�R��&WGW&�deu��dĔD�D�E�S��ЧР��������������������������������������������G&V��f�p�����������������������������������������$U5T�5DD�D��4�E�R4�VtVDV��E�㣥6WDf��B���D���R������6�V6��FW"���U��DU"����$U5T��#������BF�Rf��W"7FFR�6��F���R7W&RF�B7G&V֖��6�B ����F�R֖FF��7F'F���7F�����4WF���4��V7D�6��f�f��W"��74f��W"�����6��6WBF�Rf��BV�W72F�Rf��W"�27F�VB��b��f��W"��7FFR�7FFU�F�VB���&WGW&�deu����D�TC��Р��F�R6WB��6�&��GWBf��G2FWV�2�F�R��WBf��B���6��bF�R��WB���2�B6��7FVB�&WGW&�f��&R6�R��b��f��W"����WB��46��7FVB�����&WGW&�deu������5DTC��Р���bF�R���2�VG�W6��F��2f��B�F�W&Rw2�F���F�F���b��46��7FVB��bb7W'&V��F�G�R���������b��6WDf��B�&WGW&�5����Р��6VR�bF��2�F�G�R�266WF&���b���"�6�V6��F�G�R��4�F�G�R������5�����&WGW&��#��Р���bvRw&R6��7FVBF�F��G&V�f��W"�vR�fRF���P��7W&RF�BF�RF��G&V�f��W"66WG2F��2�F�G�R��b��46��7FVB������"�vWD6��7FVB���VW'�66WB������b��"�5�����&WGW&�deu��dĔD�D�E�S��ТР���r��R�FRF�Bg&��r��F��2�2F�R�ǒf��B��VB����&VgW6R����'WBF��2��F�R6�V6��F�G�R��6�R&�R��6WDf��B�E%TS�����������6����F�Rf��B��&V6��7F���b�6W76'���b��46��7FVB������f��W"��w&��&V6��7B�F��2���Р�&WGW&��U%$���Р��$U5T�5DD�D��4�E�R4�VtVDV��E�㣤vWDf��B���D���R����������7&VFT�F�G�R�f�����&WGW&�5����Р��$U5T�5DD�D��4�E�R4�VtVDV��E�㣤vWD��W$�6&�ƗF�W2�����6�������6��R�����F�R6WB��6�&��GWBf��G2FWV�2�F�R��WBf��B���6��bF�R��WB���2�B6��7FVB�&WGW&�f��&R6�R��b��f��W"����WB��46��7FVB�����&WGW&�deu������5DTC��Р��&WG&�WfRF�R7W'&V�V��W"6�f�wW&F����Tu���U%��d�r�3���f��W"��V��W"�WD�GWEG�R�f�2������bF�RV��W"�2��d%"�FRvWE7G&V�2���6�B�����V@��b��2��&�&��f'%�fb����6����ТV�R���6����f��W"��64�ӲР���6��R�6��V��TD��5E$T�4�d�u�2���&WGW&�5����Р��$U5T�5DD�D��4�E�R4�VtVDV��E�㣤vWE7G&V�2������W����D���R����%�DR�442�����F�R6WB��6�&��GWBf��G2FWV�2�F�R��WBf��B���6��bF�R��WB���2�B6��7FVB�&WGW&�f��&R6�R��b��f��W"����WB��46��7FVB�����&WGW&�deu������5DTC��Р���bvRF�wB�fR6&�ƗF�W2'&�vWE7G&V�2���6�B�����V@��b��f��W"��64����&WGW&�U����ð����bF�RV��W"�2��d%"�FRvWE7G&V�2���6�B�����V@��Tu���U%��d�r�3���f��W"��V��W"�WD�GWEG�R�f�2����b��2��&�&��f'%�fb�&WGW&�U����ð���b����W���&WGW&�U�dĔD$s���b����W���f��W"��64�Ғ&WGW&�5��S�����BF�R�Tr��W#2vfTf��DW�7G'V7GW&Rv�F�F�R&�&�FRV�&�W2 ��f�F��2��G&V��f�r��W�V�������7&VFT�F�G�R�f������b�������&WGW&�U�UD���%����DT4�$U�E"��Tt��U#5tdTd��B��7wff�������$f��B������������G�R��D�E�U�VF�������7V'G�R��D�5T%E�U�3�������$f��VE6��U6��2�E%TS�������%FV����&W76���d�S����������6��R��E�TddU%���S�������f��GG�R�d��E�fTf��DW��������6$f��B�6��V���Tt��U#5tdTd��B�����7wff��vg��f��EFr�tdU���E�Tt��U#3���7wff��vg��6��V��#���7wff��vg��6��5W%6V2��f��W"��GWD65����W�����&FS���7wff��vg��ft'�FW5W%6V2�tUE�D$DR��f��W"��GWD65����W����E&FR����7wff��vg��&�6�Ɩv�����7wff��vg��&�G5W%6������7wff��vg��%6��R�6��V���Tt��U#5tdTd��B��6��V��tdTd��DU������7wff��t�B��Tt��U#5��Ts���7wff��fGtf�w2��Tt��U#5��u�DD�����7wff����6�6��R�tUE�$���D���f��W"��GWD65����W����E&FR��f��W"��GWD65����W�����&FR����7wff���&�5W$&�6�����7wff����V4FV�������6WBWF�R6���TD��5E$T�4�d�u�27G'V7GW&P��vR&R�ǒW6��F�R4��T�V����F�R7G'V7GW&P�DT4�$U�E"�TD��5E$T�4�d�u�2�662�442�����W&�V�'��662�6��V��TD��5E$T�4�d�u�2����662�wV�B��D�E�U�VF�󰠢662�֖�V���V����662��������V��#��662�6��V�w&��&�G�����662�֖�V���g&WVV����7wff��vg��6��5W%6V3��662��������g&WVV����7wff��vg��6��5W%6V3��662�6��g&WVV��w&��&�G�����662�֖�V��G5W%6����7wff��vg��&�G5W%6����662�������G5W%6����7wff��vg��&�G5W%6����662�&�G5W%6��w&��&�G�����&WGW&�5����Р�￿