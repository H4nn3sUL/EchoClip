/*
 *      Get Audio routines source file
 *
 *      Copyright (c) 1999 Albert L Faber
 *                    2008-2017 Robert Hegemann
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

/* $Id: get_audio.c,v 1.167 2017/09/06 15:07:29 robert Exp $ */


#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <assert.h>

#ifdef HAVE_LIMITS_H
# include <limits.h>
#endif

#include <stdio.h>

#ifdef STDC_HEADERS
# include <stdlib.h>
# include <string.h>
#else
# ifndef HAVE_STRCHR
#  define strchr index
#  define strrchr rindex
# endif
char   *strchr(), *strrchr();
# ifndef HAVE_MEMCPY
#  define memcpy(d, s, n) bcopy ((s), (d), (n))
#  define memmove(d, s, n) bcopy ((s), (d), (n))
# endif
#endif

#ifdef HAVE_INTTYPES_H
# include <inttypes.h>
#else
# ifdef HAVE_STDINT_H
#  include <stdint.h>
# endif
#endif

#define         MAX_U_32_NUM            0xFFFFFFFF


#include <math.h>

#if defined(__riscos__)
# include <kernel.h>
# include <sys/swis.h>
#elif defined(_WIN32)
# include <sys/types.h>
# include <sys/stat.h>
#else
# include <sys/stat.h>
#endif

#ifdef __sun__
/* woraround for SunOS 4.x, it has SEEK_* defined here */
#include <unistd.h>
#endif

#include "lame.h"
#include "main.h"
#include "get_audio.h"
#include "lametime.h"
#include "console.h"

#ifdef WITH_DMALLOC
#include <dmalloc.h>
#endif

#ifndef STR
# define __STR(x)  #x
# define STR(x)    __STR(x)
#define __LOC__ __FILE__ "("STR(__LINE__)") : "
#endif


#define FLOAT_TO_UNSIGNED(f) ((unsigned long)(((long)((f) - 2147483648.0)) + 2147483647L + 1))
#define UNSIGNED_TO_FLOAT(u) (((double)((long)((u) - 2147483647L - 1))) + 2147483648.0)

static unsigned int uint32_high_low(unsigned char *bytes)
{
    uint32_t const hh = bytes[0];
    uint32_t const hl = bytes[1];
    uint32_t const lh = bytes[2];
    uint32_t const ll = bytes[3];
    return (hh << 24) | (hl << 16) | (lh << 8) | ll;
}

static double
read_ieee_extended_high_low(FILE * fp)
{
    unsigned char bytes[10];
    memset(bytes, 0, 10);
    fread(bytes, 1, 10, fp);
    {
        int32_t const s = (bytes[0] & 0x80);
        int32_t const e_h = (bytes[0] & 0x7F);
        int32_t const e_l = bytes[1];
        int32_t e = (e_h << 8) | e_l;
        uint32_t const hm = uint32_high_low(bytes + 2);
        uint32_t const lm = uint32_high_low(bytes + 6);
        double  result = 0;
        if (e != 0 || hm != 0 || lm != 0) {
            if (e == 0x7fff) {
                result = HUGE_VAL;
            }
            else {
                double  mantissa_h = UNSIGNED_TO_FLOAT(hm);
                double  mantissa_l = UNSIGNED_TO_FLOAT(lm);
                e -= 0x3fff;
                e -= 31;
                result = ldexp(mantissa_h, e);
                e -= 32;
                result += ldexp(mantissa_l, e);
            }
        }
        return s ? -result : result;
    }
}


static int
read_16_bits_low_high(FILE * fp)
{
    unsigned char bytes[2] = { 0, 0 };
    fread(bytes, 1, 2, fp);
    {
        int32_t const low = bytes[0];
        int32_t const high = (signed char) (bytes[1]);
        return (high << 8) | low;
    }
}


static int
read_32_bits_low_high(FILE * fp)
{
    unsigned char bytes[4] = { 0, 0, 0, 0 };
    fread(bytes, 1, 4, fp);
    {
        int32_t const low = bytes[0];
        int32_t const medl = bytes[1];
        int32_t const medh = bytes[2];
        int32_t const high = (signed char) (bytes[3]);
        return (high << 24) | (medh << 16) | (medl << 8) | low;
    }
}

static int
read_16_bits_high_low(FILE * fp)
{
    unsigned char bytes[2] = { 0, 0 };
    fread(bytes, 1, 2, fp);
    {
        int32_t const low = bytes[1];
        int32_t const high = (signed char) (bytes[0]);
        return (high << 8) | low;
    }
}

static int
read_32_bits_high_low(FILE * fp)
{
    unsigned char bytes[4] = { 0, 0, 0, 0 };
    fread(bytes, 1, 4, fp);
    {
        int32_t const low = bytes[3];
        int32_t const medl = bytes[2];
        int32_t const medh = bytes[1];
        int32_t const high = (signed char) (bytes[0]);
        return (high << 24) | (medh << 16) | (medl << 8) | low;
    }
}

static void
write_16_bits_low_high(FILE * fp, int val)
{
    unsigned char bytes[2];
    bytes[0] = (val & 0xff);
    bytes[1] = ((val >> 8) & 0xff);
    fwrite(bytes, 1, 2, fp);
}

static void
write_32_bits_low_high(FILE * fp, int val)
{
    unsigned char bytes[4];
    bytes[0] = (val & 0xff);
    bytes[1] = ((val >> 8) & 0xff);
    bytes[2] = ((val >> 16) & 0xff);
    bytes[3] = ((val >> 24) & 0xff);
    fwrite(bytes, 1, 4, fp);
}

#ifdef LIBSNDFILE

#include <sndfile.h>


#else

typedef void SNDFILE;

#endif /* ifdef LIBSNDFILE */



typedef struct blockAlign_struct {
    unsigned long offset;
    unsigned long blockSize;
} blockAlign;

typedef struct IFF_AIFF_struct {
    short   numChannels;
    unsigned long numSampleFrames;
    short   sampleSize;
    double  sampleRate;
    unsigned long sampleType;
    blockAlign blkAlgn;
} IFF_AIFF;



struct PcmBuffer {
    void   *ch[2];           /* buffer for each channel */
    int     w;               /* sample width */
    int     n;               /* number samples allocated */
    int     u;               /* number samples used */
    int     skip_start;      /* number samples to ignore at the beginning */
    int     skip_end;        /* number samples to ignore at the end */
};

typedef struct PcmBuffer PcmBuffer;

static void
initPcmBuffer(PcmBuffer * b, int w)
{
    b->ch[0] = 0;
    b->ch[1] = 0;
    b->w = w;
    b->n = 0;
    b->u = 0;
    b->skip_start = 0;
    b->skip_end = 0;
}

static void
freePcmBuffer(PcmBuffer * b)
{
    if (b != 0) {
        free(b->ch[0]);
        free(b->ch[1]);
        b->ch[0] = 0;
        b->ch[1] = 0;
        b->n = 0;
        b->u = 0;
    }
}

static int
addPcmBuffer(PcmBuffer * b, void *a0, void *a1, int read)
{
    int     a_n;

    if (b == 0) {
        return 0;
    }
    if (read < 0) {
        return b->u - b->skip_end;
    }
    if (b->skip_start >= read) {
        b->skip_start -= read;
        return b->u - b->skip_end;
    }
    a_n = read - b->skip_start;

    if (b != 0 && a_n > 0) {
        int const a_skip = b->w * b->skip_start;
        int const a_want = b->w * a_n;
        int const b_used = b->w * b->u;
        int const b_have = b->w * b->n;
        int const b_need = b->w * (b->u + a_n);
        if (b_have < b_need) {
            b->n = b->u + a_n;
            b->ch[0] = realloc(b->ch[0], b_need);
            b->ch[1] = realloc(b->ch[1], b_need);
        }
        b->u += a_n;
        if (b->ch[0] != 0 && a0 != 0) {
            char   *src = a0;
            char   *dst = b->ch[0];
            memcpy(dst + b_used, src + a_skip, a_want);
        }
        if (b->ch[1] != 0 && a1 != 0) {
            char   *src = a1;
            char   *dst = b->ch[1];
            memcpy(dst + b_used, src + a_skip, a_want);
        }
    }
    b->skip_start = 0;
    return b->u - b->skip_end;
}

static int
takePcmBuffer(PcmBuffer * b, void *a0, void *a1, int a_n, int mm)
{
    if (a_n > mm) {
        a_n = mm;
    }
    if (b != 0 && a_n > 0) {
        int const a_take = b->w * a_n;
        if (a0 != 0 && b->ch[0] != 0) {
            memcpy(a0, b->ch[0], a_take);
        }
        if (a1 != 0 && b->ch[1] != 0) {
            memcpy(a1, b->ch[1], a_take);
        }
        b->u -= a_n;
        if (b->u < 0) {
            b->u = 0;
            return a_n;
        }
        if (b->ch[0] != 0) {
            memmove(b->ch[0], (char *) b->ch[0] + a_take, b->w * b->u);
        }
        if (b->ch[1] != 0) {
            memmove(b->ch[1], (char *) b->ch[1] + a_take, b->w * b->u);
        }
    }
    return a_n;
}

/* global data for get_audio.c. */
typedef struct get_audio_global_data_struct {
    int     count_samples_carefully;
    int     pcmbitwidth;
    int     pcmswapbytes;
    int     pcm_is_unsigned_8bit;
    int     pcm_is_ieee_float;
    unsigned int num_samples_read;
    FILE   *music_in;
    SNDFILE *snd_file;
    hip_t   hip;
    PcmBuffer pcm32;
    PcmBuffer pcm16;
    size_t  in_id3v2_size;
    unsigned char* in_id3v2_tag;
} get_audio_global_data;

static get_audio_global_data global;



#ifdef AMIGA_MPEGA
int     lame_decode_initfile(const char *fullname, mp3data_struct * const mp3data);
#else
int     lame_decode_initfile(FILE * fd, mp3data_struct * mp3data, int *enc_delay, int *enc_padding);
#endif

/* read mp3 file until mpglib returns one frame of PCM data */
static int lame_decode_fromfile(FILE * fd, short int pcm_l[], short int pcm_r[],
                                mp3data_struct * mp3data);


static int read_samples_pcm(FILE * musicin, int sample_buffer[2304], int samples_to_read);
static int read_samples_mp3(lame_t gfp, FILE * musicin, short int mpg123pcm[2][1152]);
#ifdef LIBSNDFILE
static SNDFILE *open_snd_file(lame_t gfp, char const *inPath);
#endif
static FILE *open_mpeg_file(lame_t gfp, char const *inPath, int *enc_delay, int *enc_padding);
static FILE *open_wave_file(lame_t gfp, char const *inPath, int *enc_delay, int *enc_padding);
static int close_input_file(FILE * musicin);


static  size_t
min_size_t(size_t a, size_t b)
{
    if (a < b) {
        return a;
    }
    return b;
}

enum ByteOrder machine_byte_order(void);

enum ByteOrder
machine_byte_order(void)
{
    long    one = 1;
    return !(*((char *) (&one))) ? ByteOrderBigEndian : ByteOrderLittleEndian;
}



/* Replacement for forward fseek(,,SEEK_CUR), because fseek() fails on pipes */


static int
fskip(FILE * fp, long offset, int whence)
{
#ifndef PIPE_BUF
    char    buffer[4096];
#else
    char    buffer[PIPE_BUF];
#endif

/* S_ISFIFO macro is defined on newer Linuxes */
#ifndef S_ISFIFO
# ifdef _S_IFIFO
    /* _S_IFIFO is defined on Win32 and Cygwin */
#  define S_ISFIFO(m) (((m)&_S_IFIFO) == _S_IFIFO)
# endif
#endif

#ifdef S_ISFIFO
    /* fseek is known to fail on pipes with several C-Library implementations
       workaround: 1) test for pipe
       2) for pipes, only relatvie seeking is possible
       3)            and only in forward direction!
       else fallback to old code
     */
    {
        int const fd = fileno(fp);
        struct stat file_stat;

        if (fstat(fd, &file_stat) == 0) {
            if (S_ISFIFO(file_stat.st_mode)) {
                if (whence != SEEK_CUR || offset < 0) {
                    return -1;
                }
                while (offset > 0) {
                    size_t const bytes_to_skip = min_size_t(sizeof(buffer), offset);
                    size_t const read = fread(buffer, 1, bytes_to_skip, fp);
                    if (read < 1) {
                        return -1;
                    }
                    assert( read <= LONG_MAX );
                    offset -= (long) read;
                }
                return 0;
            }
        }
    }
#endif
    if (0 == fseek(fp, offset, whence)) {
        return 0;
    }

    if (whence != SEEK_CUR || offset < 0) {
        if (global_ui_config.silent < 10) {
            error_printf
                ("fskip problem: Mostly the return status of functions is not evaluate so it is more secure to polute <stderr>.\n");
        }
        return -1;
    }

    while (offset > 0) {
        size_t const bytes_to_skip = min_size_t(sizeof(buffer), offset);
        size_t const read = fread(buffer, 1, bytes_to_skip, fp);
        if (read < 1) {
            return -1;
        }
        assert( read <= LONG_MAX );
        offset -= (long) read;
    }

    return 0;
}


static  off_t
lame_get_file_size(FILE * fp)
{
    struct stat sb;
    int     fd = fileno(fp);

    if (0 == fstat(fd, &sb))
        return sb.st_size;
    return (off_t) - 1;
}


FILE   *
init_outfile(char const *outPath, int decode)
{
    FILE   *outf;

    /* open the output file */
    if (0 == strcmp(outPath, "-")) {
        outf = stdout;
        lame_set_stream_binary_mode(outf);
    }
    else {
        outf = lame_fopen(outPath, "w+b");
#ifdef __riscos__
        /* Assign correct file type */
        if (outf != NULL) {
            char   *p, *out_path = strdup(outPath);
            for (p = out_path; *p; p++) { /* ugly, ugly to modify a string */
                switch (*p) {
                case '.':
                    *p = '/';
                    break;
                case '/':
                    *p = '.';
                    break;
                }
            }
            SetFiletype(out_path, decode ? 0xFB1 /*WAV*/ : 0x1AD /*AMPEG*/);
            free(out_path);
        }
#else
        (void) decode;
#endif
    }
    return outf;
}


static void
setSkipStartAndEnd(lame_t gfp, int enc_delay, int enc_padding)
{
    int     skip_start = 0, skip_end = 0;

    if (global_decoder.mp3_delay_set)
        skip_start = global_decoder.mp3_delay;

    switch (global_reader.input_format) {
    case sf_mp123:
        break;

    case sf_mp3:
        if (skip_start == 0) {
            if (enc_delay > -1 || enc_padding > -1) {
                if (enc_delay > -1)
                    skip_start = enc_delay + 528 + 1;
                if (enc_padding > -1)
                    skip_end = enc_padding - (528 + 1);
            }
            else
                skip_start = lame_get_encoder_delay(gfp) + 528 + 1;
        }
        else {
            /* user specified a value of skip. just add for decoder */
            skip_start += 528 + 1; /* mp3 decoder has a 528 sample delay, plus user supplied "skip" */
        }
        break;
    case sf_mp2:
        skip_start += 240 + 1;
        break;
    case sf_mp1:
        skip_start += 240 + 1;
        break;
    case sf_raw:
        skip_start += 0; /* other formats have no delay *//* is += 0 not better ??? */
        break;
    case sf_wave:
        skip_start += 0; /* other formats have no delay *//* is += 0 not better ??? */
        break;
    case sf_aiff:
        skip_start += 0; /* other formats have no delay *//* is += 0 not better ??? */
        break;
    default:
        skip_start += 0; /* other formats have no delay *//* is += 0 not better ??? */
        break;
    }
    skip_start = skip_start < 0 ? 0 : skip_start;
    skip_end = skip_end < 0 ? 0 : skip_end;
    global. pcm16.skip_start = global.pcm32.skip_start = skip_start;
    global. pcm16.skip_end = global.pcm32.skip_end = skip_end;
}



int
init_infile(lame_t gfp, char const *inPath)
{
    int     enc_delay = 0, enc_padding = 0;
    /* open the input file */
    global. count_samples_carefully = 0;
    global. num_samples_read = 0;
    global. pcmbitwidth = global_raw_pcm.in_bitwidth;
    global. pcmswapbytes = global_reader.swapbytes;
    global. pcm_is_unsigned_8bit = global_raw_pcm.in_signed == 1 ? 0 : 1;
    global. pcm_is_ieee_float = 0;
    global. hip = 0;
    global. music_in = 0;
    global. snd_file = 0;
    global. in_id3v2_size = 0;
    global. in_id3v2_tag = 0;
    if (is_mpeg_file_format(global_reader.input_format)) {
        global. music_in = open_mpeg_file(gfp, inPath, &enc_delay, &enc_padding);
    }
    else {
#ifdef LIBSNDFILE
        if (strcmp(inPath, "-") != 0) { /* not for stdin */
            global. snd_file = open_snd_file(gfp, inPath);
        }
#endif
        if (global.snd_file == 0) {
            global. music_in = open_wave_file(gfp, inPath, &enc_delay, &enc_padding);
        }
    }
    initPcmBuffer(&global.pcm32, sizeof(int));
    initPcmBuffer(&global.pcm16, sizeof(short));
    setSkipStartAndEnd(gfp, enc_delay, enc_padding);
    {
        unsigned long n = lame_get_num_samples(gfp);
        if (n != MAX_U_32_NUM) {
            unsigned long const discard = global.pcm32.skip_start + global.pcm32.skip_end;
            lame_set_num_samples(gfp, n > discard ? n - discard : 0);
        }
    }
    return (global.snd_file != NULL || global.music_in != NULL) ? 1 : -1;
}

int
samples_to_skip_at_start(void)
{
    return global.pcm32.skip_start;
}

int
samples_to_skip_at_end(void)
{
    return global.pcm32.skip_end;
}

void
close_infile(void)
{
#if defined(HAVE_MPGLIB)
    if (global.hip != 0) {
        hip_decode_exit(global.hip); /* release mp3decoder memory */
        global. hip = 0;
    }
#endif
    close_input_file(global.music_in);
#ifdef LIBSNDFILE
    if (global.snd_file) {
        if (sf_close(global.snd_file) != 0) {
            if (global_ui_config.silent < 10) {
                error_printf("Could not close sound file \n");
            }
        }
        global. snd_file = 0;
    }
#endif
    freePcmBuffer(&global.pcm32);
    freePcmBuffer(&global.pcm16);
    global. music_in = 0;
    free(global.in_id3v2_tag);
    global.in_id3v2_tag = 0;
    global.in_id3v2_size = 0;
}


static int
        get_audio_common(lame_t gfp, int buffer[2][1152], short buffer16[2][1152]);

/************************************************************************
*
* get_audio()
*
* PURPOSE:  reads a frame of audio data from a file to the buffer,
*   aligns the data for future processing, and separates the
*   left and right channels
*
************************************************************************/
int
get_audio(lame_t gfp, int buffer[2][1152])
{
    int     used = 0, read = 0;
    do {
        read = get_audio_common(gfp, buffer, NULL);
        used = addPcmBuffer(&global.pcm32, buffer[0], buffer[1], read);
    } while (used <= 0 && read > 0);
    if (read < 0) {
        return read;
    }
    if (global_reader.swap_channel == 0)
        return takePcmBuffer(&global.pcm32, buffer[0], buffer[1], used, 1152);
    else
        return takePcmBuffer(&global.pcm32, buffer[1], buffer[0], used, 1152);
}

/*
  get_audio16 - behave as the original get_audio function, with a limited
                16 bit per sample output
*/
int
get_audio16(lame_t gfp, short buffer[2][1152])
{
    int     used = 0, read = 0;
    do {
        read = get_audio_common(gfp, NULL, buffer);
        used = addPcmBuffer(&global.pcm16, buffer[0], buffer[1], read);
    } while (used <= 0 && read > 0);
    if (read < 0) {
        return read;
    }
    if (global_reader.swap_channel == 0)
        return takePcmBuffer(&global.pcm16, buffer[0], buffer[1], used, 1152);
    else
        return takePcmBuffer(&global.pcm16, buffer[1], buffer[0], used, 1152);
}

/************************************************************************
  get_audio_common - central functionality of get_audio*
    in: gfp
        buffer    output to the int buffer or 16-bit buffer
   out: buffer    int output    (if buffer != NULL)
        buffer16  16-bit output (if buffer == NULL) 
returns: samples read
note: either buffer or buffer16 must be allocated upon call
*/
static int
get_audio_common(lame_t gfp, int buffer[2][1152], short buffer16[2][1152])
{
    const int num_channels = lame_get_num_channels(gfp);
    const int framesize = lame_get_framesize(gfp);
    int     insamp[2 * 1152];
    short   buf_tmp16[2][1152];
    int     samples_read;
    int     samples_to_read;
    unsigned int remaining;
    int     i;
    int    *p;

    /* sanity checks, that's what we expect to be true */
    if ((num_channels < 1 || 2 < num_channels)
      ||(framesize < 1 || 1152 < framesize)) {
        if (global_ui_config.silent < 10) {
            error_printf("Error: internal problem!\n");
        }
        return -1;
    }

    /* 
     * NOTE: LAME can now handle arbritray size input data packets,
     * so there is no reason to read the input data in chuncks of
     * size "framesize".  EXCEPT:  the LAME graphical frame analyzer 
     * will get out of sync if we read more than framesize worth of data.
     */

    samples_to_read = framesize;

    /* if this flag has been set, then we are carefull to read
     * exactly num_samples and no more.  This is useful for .wav and .aiff
     * files which have id3 or other tags at the end.  Note that if you
     * are using LIBSNDFILE, this is not necessary 
     */
    if (global.count_samples_carefully) {
        unsigned int tmp_num_samples;
        /* get num_samples */
        if (is_mpeg_file_format(global_reader.input_format)) {
            tmp_num_samples = global_decoder.mp3input_data.nsamp;
        }
        else {
            tmp_num_samples = lame_get_num_samples(gfp);
        }
        if (global.num_samples_read < tmp_num_samples) {
            remaining = tmp_num_samples - global.num_samples_read;
        }
        else {
            remaining = 0;
        }
        if (remaining < (unsigned int) framesize && 0 != tmp_num_samples)
            /* in case the input is a FIFO (at least it's reproducible with
               a FIFO) tmp_num_samples may be 0 and therefore remaining
               would be 0, but we need to read some samples, so don't
               change samples_to_read to the wrong value in this case */
            samples_to_read = remaining;
    }

    if (is_mpeg_file_format(global_reader.input_format)) {
        if (buffer != NULL)
            samples_read = read_samples_mp3(gfp, global.music_in, buf_tmp16);
        else
            samples_read = read_samples_mp3(gfp, global.music_in, buffer16);
        if (samples_read < 0) {
            return samples_read;
        }
    }
    else {
        if (global.snd_file) {
#ifdef LIBSNDFILE
            samples_read = sf_read_int(global.snd_file, insamp, num_channels * samples_to_read);
#else
            samples_read = 0;
#endif
        }
        else {
            samples_read =
                read_samples_pcm(global.music_in, insamp, num_channels * samples_to_read);
        }
        if (samples_read < 0) {
            return samples_read;
        }
        p = insamp + samples_read;
        samples_read /= num_channels;
        if (buffer != NULL) { /* output to int buffer */
            if (num_channels == 2) {
                for (i = samples_read; --i >= 0;) {
                    buffer[1][i] = *--p;
      ��￾�z{���q�^￿�7B3"&�G2�F�Rf���fR�VG�&VV���&VB��vRw&R&WGG�7W&RF�BvRw&R��rB��dbf�����������������������������������������������������������������������������������FF�2���'6U��fe�FW"�����&�f�w2�vg�d���6b������6�V���R��7V%6��R��G�T�B��FFG�R��de���S���de��db�fe�f���6VV�6��6�V���6VV�76���V������6�FF���������WB�f�fe�f��6��V���fe�f򒓰�6�V���R�&VE�%��G5�����6b����G�T�B�&VE�%��G5�����6b����b��G�T�B��de���db�bb�G�T�B��de���d2���&WGW&�����v����6�V���R������6�6��S����G�R�&VE�%��G5�����6b���6�V���R�C����DT%Ttb��&f��6�V�G�RS��rSB�2u�"�G�R��6�"��gG�R�����F�wBW6R7v�F6��W&RF���R�BV6�W"F�W6Rv'&V�rf�54����b�G�R��de���Ғ��6VV�6��6�V��6VV�76���V����7V%6��R�&VE�%��G5�����6b���6�6��R���U�fV���W%�e��FW5��V�F��7V%6��R���6�V���R�6�6��S����fe�f�����V���6��B�&VE�e��G5�����6b���6�6��R�#���fe�f�����g&�2�&VE�%��G5�����6b���6�6��R�C���fe�f�6��6��R��6��B�&VE�e��G5�����6b���6�6��R�#���fe�f�6��&FR�&VE�VU��FV�VE�����6b���6�6��R����b�G�T�B��de���d2���FFG�R�&VE�%��G5�����6b���6�6��R�C��Т�b�g6���6b�6�6��R�4TT��U"����&WGW&����ТV�R�b�G�R��de��4����6VV�76���V����7V%6��R�&VE�%��G5�����6b���6�6��R���U�fV���W%�e��FW5��V�F��7V%6��R���6�V���R�6�6��S����fe�f�&ƴ���g6WB�&VE�%��G5�����6b���6�6��R�C���fe�f�&ƴ��&�6�6��R�&VE�%��G5�����6b���6�6��R�C����fe�f�6��G�R��de��4�����b�6VV�6��6�V������b�g6���6b������fe�f�&ƴ���g6WB�4TT��U"����&WGW&�����vRwfRf��F�RVF��FF�&VB�gW'F�W"��'&V���Т6�FF���gFV��6b����b�6�FF������6�FF�����fe�f�&ƴ���g6WC��Т�b�g6���6b�6�6��R�4TT��U"����&WGW&����ТV�R��7V%6��R�&VE�%��G5�����6b���6�6��R���U�fV���W%�e��FW5��V�F��7V%6��R���6�V���R�6�6��S����b�g6���6b�6�6��R�4TT��U"����&WGW&����ТТ�b�FFG�R��de��4����v�&�6�v'�FW2�v�&�&VFW"�v'�FW3��ТV�R�b�FFG�R��de��4$R���v�&�6�v'�FW2�v�&�&VFW"�v'�FW3��ТV�R�b�FFG�R��de���R���v�&�6�v'�FW2�v�&�&VFW"�v'�FW3��ТV�R��&WGW&����Р��DT%Ttb�%'6VB�dbVE�"��5��fb�����b�6VV�6��6�V�bb�6VV�76���V����fe�f�����g&�2��������R7W&RF�R�VFW"�26����b���fe��V6�"�f�fe�f򒐢&WGW&����b�6WE�WE�V�6��V��vg��fe�f�����V����&WGW&����b�6WE�WE���&FR�vg������fe�f�6��&FR���&WGW&����f�����WE�V�6��2�vg��fe�f�����g&�2���v�&�6��Gv�GF���fe�f�6��6��S��v�&�6��5���v�E��B���v�&�6��5�VU��B���d�����6�&������b�6�FF�������b�g6VV��6b�6�FF���4TT��UB������b�v�&�V���f�r��������W'&��&��b�$6�B&Wv��7G&V�F�VF��FF��F���"���Т&WGW&���ТР�&WGW&���Т&WGW&����Р���򢢢�������������������������������������������������������������������������'6U����FW ����U%�S�&VBF�R�VFW"g&�'�FW7G&V�G'�F�FWFW&֖�v�WF�W �����Bw2tbf����dbv�F��B&Wv�����6��R&Wv������F�6�Bv����W2�F�W&Rw2v�B6��RvRw&R&VF������g&�7FF�����W'v�6RvRvB&�&ǒ&RW6��Ɩ'6�f���ࢠ��v�V�F��2gV�F��&WGW&��F�Rf���g6WBv��&R��F��VBBF�P��&Vv�����F�R6��FFࢠ��������������������������������������������������������������������������FF�2���'6U����FW"�����&�f�w2�vg�d���6b�������G�R�&VE�%��G5�����6b����DT%Ttb��$f�'7Bv�B���WB7G&VӢS��rSB�2u�"�G�R��6�"��gG�R�� ���v�&�6�����5�&VgV�����v�&�6��5���v�E��B�v�&�&u�6���6�v�B�������&�&VFW"�WE���B�6e�s�6���VB�B�&V6W6R�B�2&WGFW"F�f����W&R2F�V��R6�R�V�&VG2���WBf��2�B7W�FVB'�����b����r���fR$r4�FF�W6RF�R�7v�F6�����b�G�R�te���db�����Bw2&�&ǒtbf������6�7B&WB�'6U�fU�FW"�vg�6b����b�&WB�6e�#2��� �v�&�6�����5�&VgV�����&WGW&�6e�#3��Т�b�&WB�����b����WE�V�6��2�vg������%�T��v�&�&VFW"��&Wvf��F������v�&�6�����5�&VgV��������WE�V�6��2�vg�����%�Tғ��ТV�P�v�&�6�����5�&VgV�����&WGW&�6e�fS��Т�b�&WB�����b�v�&�V���f�r��������W'&��&��b�%v&�s�6�'WB�V�W�FVBtdRf��E�"���ТТТV�R�b�G�R��de���Ғ����Bw2&�&ǒ��dbf������6�7B&WB�'6U��fe�FW"�vg�6b����b�&WB����v�&�6�����5�&VgV�����&WGW&�6e��fc��Т�b�&WB�����b�v�&�V���f�r��������W'&��&��b�%v&�s�6�'WB�V�W�FVB�dbf��E�"���ТТТV�R���b�v�&�V���f�r��������W'&��&��b�%v&�s�V�W�FVBVF��f��E�"���ТТ&WGW&�6e���㰧Р��7FF�2����V��Vu����'C"����vg�d����6�6��6�"6�7B���F�����V��V������V��FF������6�fFVb�dU�tĔ ��b������V6�U��Ff����6�6��fv�&�FV6�W"�6��WE�F�V��V���V��FF�������b�v�&�V���f�r��������W'&��&��b�$W'&�&VF���VFW'2���2��WBf��W2�����F����Т&WGW&���Т6V��`��b�6WE�WE�V�6��V��vg�v�&�FV6�W"�6��WE�F�FW&V���&WGW&���Т�b�6WE�WE���&FR�vg�v�&�FV6�W"�6��WE�F���&FR����&WGW&���Т�f�����WE�V�6��2�vg�v�&�FV6�W"�6��WE�F�6����&WGW&���Р��7FF�2d�����V�vfU�������vg�6�"6�7B���F�����V��V������V��FF������d����6�6�㰠��6WBF�RFVfV�2g&������6RvR6��FWFW&֖�F�V�g&�f�������WE�V�6��2�vg�����%�Tғ����b�7G&6����F��"��������WE�G&V�&��'���R��6�6���7FF�⓲�&VBg&�7F�&B��WB���ТV�R���b���6�6�������V↖�F��'&""���������b�v�&�V���f�r��������W'&��&��b�$6���Bf���W5������F����Т&WGW&���ТР��b�v�&�&VFW"�WE���B�6e�vr����b�v�&�V���f�r��������W'&��&��b�'6�'��f�&�27W�B�����2FW&V6FVB�����Т6�6U�WE�����6�6�⓰�&WGW&���ТV�R�b�v�&�&VFW"�WE���B�6e�r����77V�&r4����b�v�&�V���f�r���������6�6�U�&��b�$77V֖�&r6���WBf��"����b�v�&�&VFW"�v'�FW2��6�6�U�&��b�"�f�6��'�FR�v���"���V�P�6�6�U�&��b�%�"���Тv�&�6�v'�FW2�v�&�&VFW"�v'�FW3��ТV�R��v�&�&VFW"�WE���B�'6U����FW"�vg��6�6�⓰�Т�b�v�&�&VFW"�WE���B�6e�#2����b��V��Vu����'C"�vg��6�6����F��V��V���V��FF�����&WGW&��6�6�㰢6�6U�WE�����6�6�⓰�&WGW&���Т�b�v�&�&VFW"�WE���B�6e������6�6U�WE�����6�6�⓰�&WGW&���Р��b����WE�V�6��2�vg������%�T�bb�6�6���7FF������6�7BF��V�6��V�����WE�V�6��V��vg���F�&�6�7Bf������WE������R��6�6�⓲�G'�F�f�wW&R�B��6��2���b�f���bbF��V�6��V������G'�f��6��R�77V�"'�FW2W"6����V��v�B��g6��R��V��v�B����f����"�F��V�6��V������f�����WE�V�6��2�vg�g6��R���v�&�6�����5�&VgV�����ТТ&WGW&��6�6�㰧Р���7FF�2d�����V��Vu�������vg�6�"6�7B���F�����V��V������V��FF������d����6�6�㰠��6WBF�RFVfV�2g&������6RvR6��FWFW&֖�F�V�g&�f�������WE�V�6��2�vg�����%�Tғ����b�7G&6����F��"�������6�6���7FF�㰢���WE�G&V�&��'���R��6�6�⓲�&VBg&�7F�&B��WB���ТV�R���6�6�������V↖�F��'&""����b��6�6���������b�v�&�V���f�r��������W'&��&��b�$6���Bf���W5������F����Т&WGW&���ТТ6�fFVbԔt�Tt��b������V6�U��Ff�����F��fv�&�FV6�W"�6��WE�F�����b�v�&�V���f�r��������W'&��&��b�$W'&�&VF���VFW'2���2��WBf��W2�����F����Т6�6U�WE�����6�6�⓰�&WGW&���Т6V��`��b���V��Vu����'C"�vg��6�6����F��V��V���V��FF������6�6U�WE�����6�6�⓰�&WGW&���Т�b����WE�V�6��2�vg������%�T�bb�6�6���7FF����F�&�f������WE������R��6�6�⓲�G'�F�f�wW&R�B��6��2���b�f�������G'�f��6��R�77V�"'�FW2W"6�����b�v�&�FV6�W"�6��WE�F��G&FR����F�&�F��V6�G2Т�f���������v�&�FV6�W"�6��WE�F��G&FR����V��v�B��F��V�6��2Т�V��v�B����F��V6�G2����WE����&FR�vg������f�����WE�V�6��2�vg�F��V�6��2���v�&�FV6�W"�6��WE�F�6��F��V�6��3��v�&�6�����5�&VgV�����ТТТ&WGW&��6�6�㰧Р��7FF�2���6�6U�WE����d����6�6�␧����&WB�����b��6�6���7FF��bb�6�6������&WB�f6�6R��6�6�⓰�Т�b�&WB�����b�v�&�V���f�r��������W'&��&��b�$6���B6�6RVF����WBf���"���ТТ&WGW&�&WC��Р���6�bFVf��B��dU�tĔ"��7FF�2���6�V6���B�6�7BV��v�B6�"��VFW"����&WGW&�������VFW"�$�E�"�B���Р����6R6�V6�F��2�F�wB�����bF�W&Rw2'Vp��F��2�2��&Ǔ�6��FR�VFW"�Ǘ6�2f��Tr������W"����������FF7G&VТ��FF�2����5���v�E�#2�6�7Bf��6�7B�VFW'G"����6�7BV��v�B6�"�6�7B��VFW'G#��7FF�26�7B6�"&��e����r�r�r��r���������������Ӱ���b����b�db���db��&WGW&���f�'7B�&�G2�7B&Rsr���b����b�S���S��&WGW&�����B2&�G2&R�����b����b��������&WGW&�����Tr��������7v�F6����b�b���FVfV���66R�����Vv���W"��&WGW&����66R�#����W#2���b�v�&�&VFW"�WE���B�6e�2bbv�&�&VFW"�WE���B�6e�#2���&WGW&���Тv�&�&VFW"�WE���B�6e�3��'&V����66R�C����W#"���b�v�&�&VFW"�WE���B�6e�"bbv�&�&VFW"�WE���B�6e�#2���&WGW&���Тv�&�&VFW"�WE���B�6e�#��'&V����66R�c����W#���b�v�&�&VFW"�WE���B�6e�bbv�&�&VFW"�WE���B�6e�#2���&WGW&���Тv�&�&VFW"�WE���B�6e���'&V���Т�b����b�b�����&WGW&������W"�����������b���%�b�c���c��&WGW&���&B&�G&FR���b���%�b�2���2��&WGW&����6��g&WVV��v�F��3"�B�����������b����b������bb���b�b���Bbb&���%��E�b����5��b����&WGW&����b���5�b2��"��&WGW&���&W6W'fVBV��6�2�FR��&WGW&���Р�7FF�26��U����d�C7c%Fr�V��v�B6�"6�7B�'Vb����V��v�B��#�'Ve��b#s��V��v�B��#�'Ve��b#s��V��v�B��#"�'Ve�%�b#s��V��v�B��#2�'Ve�5�b#s��&WGW&������#�r��#��r��#"��r��#3��Р�������V6�U��Ff���d���fB��6FF�G'V7B��6FF����V��V������V��FF�������d%%DtDDFtFF����������FW"�V��V�g&�3���V��v�B6�"'Ve�Ӱ���&WC��6��U��㰢���E�FW#��6��B��6�ųS%�6�%�S%Ӱ���g&VVf��B������WB��6FF��6��V���6FF�G'V7B�����b�v�&���������V6�U���B�v�&������Тv�&�������V6�U��B�������WE�6vb�v�&����v�&�V���f�r������fg&�FV��6vb�������WE�'&�b�v�&����v�&�V���f�r������fg&�FV��'&�b�������WE�V'Vvb�v�&����fg&�FV��V'Vvb�������C���b�g&VB�'Vb����fB���␢&WGW&����f��B��v����'Ve���t�rbb'Ve���tBrbb'Ve�%��s2r������c���b�g&VB�f'Ve�E����fB���␢&WGW&����f��B�������d�C7c%Fr�f'Ve�eғ���b�v�&����C7c%���R����v�&����C7c%���R���㰢v�&����C7c%�r�����v�&����C7c%���R����b�v�&����C7c%�r�������v�&����C7c%�r�'Vb�����b�g&VB�fv�&����C7c%�u�����fB���␢&WGW&����f��B�������6��VB��F���F�6����ТV�R��v�&����C7c%���R���ТТ76W'B�����������g6���fB�������4TT��U"������C���b�g&VB�f'Vb����fB���␢&WGW&����f��B��Т�E�FW"�6�V6���B�'Vb����b��E�FW"����b�g&VB�f'Vb��"�fB��"��&WGW&����f��B���E�FW"��V��v�B6�"�'Ve���#Sb��V��v�B6�"�'Ve�Ӱ��b�v�&�V���f�r���������6�6�U�&��b�$�V��Bf�����F����"��E�FW"���Т�6��&W7B��B�W�6WBf�b'�FW2vR�fR�VG�&VB��g6���fB��E�FW"�b�4TT��U"�����&VBB�&R'�FW2F�6WBW'VffW"f��2�VFW"6�V6����b�g&VB�f'Vb����fB���␢&WGW&����f��B��Т���C��v�����5���v�E�#2�'Vb����V��v�B�����f����������������'Ve����'Ve���Ӱ��b�g&VB�'Vb�������fB����&WGW&����f��B��Р��b��'Ve�%�b�c������b�v�&�V���f�r���������6�6�U�&��b�$��WBf���2g&VVf��B�����Тg&VVf��B���Т��r'6RF�R7W'&V�'VffW"��rf��2�VFW'2�����2����vƖ"�F�f�VB6�F�Bf�F�Rf�'7Bg&�v�W&R����VFW'2&R'6VB��FFv��&RFV6�VB������WfW"�f�g&VVf��B�vR�VBF�FV6�R�V��&Rg&�����6��6FF�&�G&FRv��&RV���vR�fRFV6�VBF�Rf�'7B���g&��6��FV6�Rf�'7Bg&��W&R&V6W6RvR&R�B����WB&W&VBF����F�R�GWB���&WB����V6�S�FW'4"�v�&����'Vb���6��6�"��6FF�V��V���V��FF������b���&WB��&WGW&������&WVBV���vRFV6�RfƖB�2�VFW"���v�����6FF��VFW%�'6VB������g&VB�'Vb��6��V��'Vb��fB����b����6��V��'Vb���&WGW&����&WBТ���V6�S�FW'4"�v�&����'Vb���6��6�"��6FF�V��V����V��FF������b���&WB��&WGW&����Р��b��6FF�&�G&FR�bbg&VVf��B����b�v�&�V���f�r��������W'&��&��b�&f��F�7��������Т&WGW&����V6�U��Ff���fB��6FF�V��V���V��FF�����Р��b��6FF�F��&�2������vƖ"f�����d%"�VFW"�6�WFVB��bF��&�2��ТV�R���6WB2V����FW"�vRv��F�RwVW72&6VB�f��6��P���&�G&FR���6FF��������%�TӰ�Р���&W�E�&��b�'&WB�V��TE��S���"�WB�5�TTE��R���&W�E�&��b�'7FW&V��V��"��"�FW&V򓰢&W�E�&��b�'6��V��"�&W5���"��Ɩ��&WVV��ғ��&W�E�&��b�&g&�6��R�V��"�&�6��R���&W�E�&��b�&&�G&FR�V��"�6FF�&�G&FR���&W�E�&��b�&��g&�2�WV��"�V�g&�2���&W�E�&��b�&��6��WV��"�6FF������&W�E�&��b�&�FR�V��"��"��R�����&WGW&���Р������V6�U�&�f���&WGW&�6�P��W'&�����W"�6��2�GWB�V�F�W"Ssb�S"FWV�����2f��ࠠ�f����V6�S�FW'2���&WGW&�6�P��W'&���'WB�VB�&RFF&Vf�R�GWF���6��0����W"�6��2�GWB�V�F�W"Ssb�S"FWV�����2f��ࢢ�FF�2������V6�U�&�f���d���fB�6��B6�ŵ�6��B6�%���6FF�G'V7B��6FF������&WB���6��U������V��v�B6�"'Ve�#EӰ���f�'7B6VR�bvR7F���fRFF'VffW&VB��F�RFV6�W#���&WB����V6�S�FW'2�v�&����'Vb���6��6�"��6FF����b�&WB���&WGW&�&WC�����&VBV���vRvWBfƖB�GWBg&���f����������g&VB�'Vb��#B�fB����b��������vR&RF�R&VF��F�Rf���'WB6�V6�f�'VffW&VBFF��&WB����V6�S�FW'2�v�&����'Vb���6��6�"��6FF����b�&WB����&WGW&����F�Rv�F�f����Т'&V���Р�&WB����V6�S�FW'2�v�&����'Vb���6��6�"��6FF����b�&WB�����&WGW&����Т�b�&WB���'&V���Т&WGW&�&WC��Т6V��b�FVf��B��dU�tĔ"��𠠦����5�Vu������B�����WE������B����7v�F6����WE������B���66R6e���&WGW&���66R6e�#��&WGW&�#��66R6e�3��&WGW&�3��66R6e�#3��&WGW&����FVfV���'&V���Т&WGW&���Р��6FVf���u�%�DR�����b�fb��6FVf����t���DR���������b�fb���f��WE�VF��b�d����Fb�6��B'VffW%�%ճS%����&VB���������6�"FF�"�S"�%Ӱ�����������b�v�&�FV6�W"��6&��e�FW"bbv�&�&VFW"�v'�FW2����b�������f��������&VC�������6��B��'VffW%�ն�Ӱ��w&�FRb&�G2��v��r��FF�Ҳ�����t���DR�����FF�Ҳ����u�%�DR�����ТТV�R��f��������&VC�������6��B��'VffW%�ն����'VffW%�ն�Ӱ��w&�FRb&�G2��v��r��FF�Ҳ�����t���DR�����FF�Ҳ����u�%�DR������w&�FRb&�G2��v��r��FF�Ҳ�����t���DR�����FF�Ҳ����u�%�DR�����ТТТV�R���b�������f��������&VC�������6��B��'VffW%�ն�Ӱ��w&�FRb&�G2�r��v���FF�Ҳ����u�%�DR�����FF�Ҳ�����t���DR�����ТТV�R��f��������&VC�������6��B��'VffW%�ն����'VffW%�ն�Ӱ��w&�FRb&�G2�r��v���FF�Ҳ����u�%�DR�����FF�Ҳ�����t���DR������w&�FRb&�G2�r��v���FF�Ҳ����u�%�DR�����FF�Ҳ�����t���DR�����ТТТ�b������gw&�FR�FF����Fb���Т�b�v�&�w&�FW"��6��&�FR����ff�6���Fb���ЧР�����vWE��f�����&WGW&�v�&�����Р�6��U��6��T��EFr����vb�����f��vc��&WGW&�v�&����C7c%���S��Р�V��v�B6�"��vWD�EFr����vb�����f��vc��&WGW&�v�&����C7c%�s��Р��V��vWE�VF��2���￿