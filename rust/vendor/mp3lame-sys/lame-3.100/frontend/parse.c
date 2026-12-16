/*
 *      Command line parsing related functions
 *
 *      Copyright (c) 1999 Mark Taylor
 *                    2000-2017 Robert Hegemann
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

/* $Id: parse.c,v 1.307 2017/09/26 12:25:07 robert Exp $ */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <assert.h>
#include <ctype.h>
#include <math.h>
 
#ifdef STDC_HEADERS
# include <stdio.h>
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


#ifdef HAVE_LIMITS_H
# include <limits.h>
#endif

#include "lame.h"

#include "parse.h"
#include "main.h"
#include "get_audio.h"
#include "version.h"
#include "console.h"

#undef dimension_of
#define dimension_of(array) (sizeof(array)/sizeof(array[0]))

#ifdef WITH_DMALLOC
#include <dmalloc.h>
#endif

                 
#ifdef HAVE_ICONV
#include <iconv.h>
#include <errno.h>
#include <locale.h>
#include <langinfo.h>
#endif

#if defined _ALLOW_INTERNAL_OPTIONS
#define INTERNAL_OPTS 1
#else
#define INTERNAL_OPTS 0
#endif

#if (INTERNAL_OPTS!=0)
#include "set_get.h"
#define DEV_HELP(a) a
#else
#define DEV_HELP(a)
#define lame_set_tune(a,b) (void)0
#define lame_set_short_threshold(a,b,c) (void)0
#define lame_set_maskingadjust(a,b) (void)0
#define lame_set_maskingadjust_short(a,b) (void)0
#define lame_set_ATHcurve(a,b) (void)0
#define lame_set_preset_notune(a,b) (void)0
#define lame_set_substep(a,b) (void)0
#define lame_set_subblock_gain(a,b) (void)0
#define lame_set_sfscale(a,b) (void)0
#endif

static int const lame_alpha_version_enabled = LAME_ALPHA_VERSION;
static int const internal_opts_enabled = INTERNAL_OPTS;

/* GLOBAL VARIABLES.  set by parse_args() */
/* we need to clean this up */

ReaderConfig global_reader = { sf_unknown, 0, 0, 0, 0 };
WriterConfig global_writer = { 0 };

UiConfig global_ui_config = {0,0,0,0};

DecoderConfig global_decoder;

RawPCMConfig global_raw_pcm = 
{ /* in_bitwidth */ 16
, /* in_signed   */ -1
, /* in_endian   */ ByteOrderLittleEndian
};



/* possible text encodings */
typedef enum TextEncoding
{ TENC_RAW     /* bytes will be stored as-is into ID3 tags, which are Latin1 per definition */
, TENC_LATIN1  /* text will be converted from local encoding to Latin1, as ID3 needs it */
, TENC_UTF16   /* text will be converted from local encoding to Unicode, as ID3v2 wants it */
} TextEncoding;

#ifdef HAVE_ICONV
#define ID3TAGS_EXTENDED
/* search for Zero termination in multi-byte strings */
static size_t
strlenMultiByte(char const* str, size_t w)
{    
    size_t n = 0;
    if (str != 0) {
        size_t i, x = 0;
        for (n = 0; ; ++n) {
            x = 0;
            for (i = 0; i < w; ++i) {
                x += *str++ == 0 ? 1 : 0;
            }
            if (x == w) {
                break;
            }
        }
    }
    return n;
}


static size_t
currCharCodeSize(void)
{
    size_t n = 1;
    char dst[32];
    char* src = "A";
    char* cur_code = nl_langinfo(CODESET);
    iconv_t xiconv = iconv_open(cur_code, "ISO_8859-1");
    if (xiconv != (iconv_t)-1) {
        for (n = 0; n < 32; ++n) {
            char* i_ptr = src;
            char* o_ptr = dst;
            size_t srcln = 1;
            size_t avail = n;
            size_t rc = iconv(xiconv, &i_ptr, &srcln, &o_ptr, &avail);
            if (rc != (size_t)-1) {
                break;
            }
        }
        iconv_close(xiconv);
    }
    return n;
}

#if 0
static
char* fromLatin1( char* src )
{
    char* dst = 0;
    if (src != 0) {
        size_t const l = strlen(src);
        size_t const n = l*4;
        dst = calloc(n+4, 4);
        if (dst != 0) {
            char* cur_code = nl_langinfo(CODESET);
            iconv_t xiconv = iconv_open(cur_code, "ISO_8859-1");
            if (xiconv != (iconv_t)-1) {
                char* i_ptr = src;
                char* o_ptr = dst;
                size_t srcln = l;
                size_t avail = n;                
                iconv(xiconv, &i_ptr, &srcln, &o_ptr, &avail);
                iconv_close(xiconv);
            }
        }
    }
    return dst;
}

static
char* fromUtf16( char* src )
{
    char* dst = 0;
    if (src != 0) {
        size_t const l = strlenMultiByte(src, 2);
        size_t const n = l*4;
        dst = calloc(n+4, 4);
        if (dst != 0) {
            char* cur_code = nl_langinfo(CODESET);
            iconv_t xiconv = iconv_open(cur_code, "UTF-16LE");
            if (xiconv != (iconv_t)-1) {
                char* i_ptr = (char*)src;
                char* o_ptr = dst;
                size_t srcln = l*2;
                size_t avail = n;                
                iconv(xiconv, &i_ptr, &srcln, &o_ptr, &avail);
                iconv_close(xiconv);
            }
        }
    }
    return dst;
}
#endif

static
char* toLatin1( char* src )
{
    size_t w = currCharCodeSize();
    char* dst = 0;
    if (src != 0) {
        size_t const l = strlenMultiByte(src, w);
        size_t const n = l*4;
        dst = calloc(n+4, 4);
        if (dst != 0) {
            char* cur_code = nl_langinfo(CODESET);
            iconv_t xiconv = iconv_open("ISO_8859-1//TRANSLIT", cur_code);
            if (xiconv != (iconv_t)-1) {
                char* i_ptr = (char*)src;
                char* o_ptr = dst;
                size_t srcln = l*w;
                size_t avail = n;
                iconv(xiconv, &i_ptr, &srcln, &o_ptr, &avail);
                iconv_close(xiconv);
            }
        }
    }
    return dst;
}


static
char* toUtf16( char* src )
{
    size_t w = currCharCodeSize();
    char* dst = 0;
    if (src != 0) {
        size_t const l = strlenMultiByte(src, w);
        size_t const n = (l+1)*4;
        dst = calloc(n+4, 4);
        if (dst != 0) {
            char* cur_code = nl_langinfo(CODESET);
            iconv_t xiconv = iconv_open("UTF-16LE//TRANSLIT", cur_code);
            dst[0] = 0xff;
            dst[1] = 0xfe;
            if (xiconv != (iconv_t)-1) {
                char* i_ptr = (char*)src;
                char* o_ptr = &dst[2];
                size_t srcln = l*w;
                size_t avail = n;
                iconv(xiconv, &i_ptr, &srcln, &o_ptr, &avail);
                iconv_close(xiconv);
            }
        }
    }
    return dst;
}
#endif

#if defined( _WIN32 ) && !defined(__MINGW32__)
#define ID3TAGS_EXTENDED

char* toLatin1(char const* s)
{
    return utf8ToLatin1(s);
}

unsigned short* toUtf16(char const* s)
{
    return utf8ToUtf16(s);
}
#endif

static int evaluateArgument(char const* token, char const* arg, char* _EndPtr)
{
    if (arg != 0 && arg != _EndPtr)
        return 1;
    error_printf("WARNING: argument missing for '%s'\n", token);
    return 0;
}

static int getDoubleValue(char const* token, char const* arg, double* ptr)
{
    char *_EndPtr=0;
    double d = strtod(arg, &_EndPtr);
    if (ptr != 0) {
        *ptr = d;
    }
    return evaluateArgument(token, arg, _EndPtr);
}

static int getIntValue(char const* token, char const* arg, int* ptr)
{
    char *_EndPtr=0;
    long d = strtol(arg, &_EndPtr, 10);
    if (ptr != 0) {
        *ptr = d;
    }
    return evaluateArgument(token, arg, _EndPtr);
}

#ifdef ID3TAGS_EXTENDED
static int
set_id3v2tag(lame_global_flags* gfp, int type, unsigned short const* str)
{
    switch (type)
    {
        case 'a': return id3tag_set_textinfo_utf16(gfp, "TPE1", str);
        case 't': return id3tag_set_textinfo_utf16(gfp, "TIT2", str);
        case 'l': return id3tag_set_textinfo_utf16(gfp, "TALB", str);
        case 'g': return id3tag_set_textinfo_utf16(gfp, "TCON", str);
        case 'c': return id3tag_set_comment_utf16(gfp, 0, 0, str);
        case 'n': return id3tag_set_textinfo_utf16(gfp, "TRCK", str);
        case 'y': return id3tag_set_textinfo_utf16(gfp, "TYER", str);
        case 'v': return id3tag_set_fieldvalue_utf16(gfp, str);
    }
    return 0;
}
#endif

static int
set_id3tag(lame_global_flags* gfp, int type, char const* str)
{
    switch (type)
    {
        case 'a': return id3tag_set_artist(gfp, str), 0;
        case 't': return id3tag_set_title(gfp, str), 0;
        case 'l': return id3tag_set_album(gfp, str), 0;
        case 'g': return id3tag_set_genre(gfp, str);
        case 'c': return id3tag_set_comment(gfp, str), 0;
        case 'n': return id3tag_set_track(gfp, str);
        case 'y': return id3tag_set_year(gfp, str), 0;
        case 'v': return id3tag_set_fieldvalue(gfp, str);
    }
    return 0;
}

static int
id3_tag(lame_global_flags* gfp, int type, TextEncoding enc, char* str)
{
    void* x = 0;
    int result;
    if (enc == TENC_UTF16 && type != 'v' ) {
        id3_tag(gfp, type, TENC_LATIN1, str); /* for id3v1 */
    }
    switch (enc) 
    {
        default:
#ifdef ID3TAGS_EXTENDED
        case TENC_LATIN1: x = toLatin1(str); break;
        case TENC_UTF16:  x = toUtf16(str);   break;
#else
        case TENC_RAW:    x = strdup(str);   break;
#endif
    }
    switch (enc)
    {
        default:
#ifdef ID3TAGS_EXTENDED
        case TENC_LATIN1: result = set_id3tag(gfp, type, x);   break;
        case TENC_UTF16:  result = set_id3v2tag(gfp, type, x); break;
#else
        case TENC_RAW:    result = set_id3tag(gfp, type, x);   break;
#endif
    }
    free(x);
    return result;
}




/************************************************************************
*
* license
*
* PURPOSE:  Writes version and license to the file specified by fp
*
************************************************************************/

static int
lame_version_print(FILE * const fp)
{
    const char *b = get_lame_os_bitness();
    const char *v = get_lame_version();
    const char *u = get_lame_url();
    const size_t lenb = strlen(b);
    const size_t lenv = strlen(v);
    const size_t lenu = strlen(u);
    const size_t lw = 80;       /* line width of terminal in characters */
    const size_t sw = 16;       /* static width of text */

    if (lw >= lenb + lenv + lenu + sw || lw < lenu + 2)
        /* text fits in 80 chars per line, or line even too small for url */
        if (lenb > 0)
            fprintf(fp, "LAME %s version %s (%s)\n\n", b, v, u);
        else
            fprintf(fp, "LAME version %s (%s)\n\n", v, u);
    else {
        int const n_white_spaces = (int)((lenu+2) > lw ? 0 : lw-2-lenu);
        /* text too long, wrap url into next line, right aligned */
        if (lenb > 0)
            fprintf(fp, "LAME %s version %s\n%*s(%s)\n\n", b, v, n_white_spaces, "", u);
        else
            fprintf(fp, "LAME version %s\n%*s(%s)\n\n", v, n_white_spaces, "", u);
    }
    if (lame_alpha_version_enabled)
        fprintf(fp, "warning: alpha versions should be used for testing only\n\n");


    return 0;
}

static int
print_license(FILE * const fp)
{                       /* print version & license */
    lame_version_print(fp);
    fprintf(fp,
            "Copyright (c) 1999-2011 by The LAME Project\n"
            "Copyright (c) 1999,2000,2001 by Mark Taylor\n"
            "Copyright (c) 1998 by Michael Cheng\n"
            "Copyright (c) 1995,1996,1997 by Michael Hipp: mpglib\n" "\n");
    fprintf(fp,
            "This library is free software; you can redistribute it and/or\n"
            "modify it under the terms of the GNU Library General Public\n"
            "License as published by the Free Software Foundation; either\n"
            "version 2 of the License, or (at your option) any later version.\n"
            "\n");
    fprintf(fp,
            "This library is distributed in the hope that it will be useful,\n"
            "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
            "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU\n"
            "Library General Public License for more details.\n"
            "\n");
    fprintf(fp,
            "You should have received a copy of the GNU Library General Public\n"
            "License along with this program. If not, see\n"
            "<http://www.gnu.org/licenses/>.\n");
    return 0;
}


/************************************************************************
*
* usage
*
* PURPOSE:  Writes command line syntax to the file specified by fp
*
************************************************************************/

int
usage(FILE * const fp, const char *ProgramName)
{                       /* print general syntax */
    lame_version_print(fp);
    fprintf(fp,
            "usage: %s [options] <infile> [outfile]\n"
            "\n"
            "    <infile> and/or <outfile> can be \"-\", which means stdin/stdout.\n"
            "\n"
            "Try:\n"
            "     \"%s --help\"           for general usage information\n"
            " or:\n"
            "     \"%s --preset help\"    for information on suggested predefined settings\n"
            " or:\n"
            "     \"%s --longhelp\"\n"
            "  or \"%s -?\"              for a complete options list\n\n",
            ProgramName, ProgramName, ProgramName, ProgramName, ProgramName);
    return 0;
}


/************************************************************************
*
* usage
*
* PURPOSE:  Writes command line syntax to the file specified by fp
*           but only the most important ones, to fit on a vt100 terminal
*
************************************************************************/

int
short_help(const lame_global_flags * gfp, FILE * const fp, const char *ProgramName)
{                       /* print short syntax help */
    lame_version_print(fp);
    fprintf(fp,
            "usage: %s [options] <infile> [outfile]\n"
            "\n"
            "    <infile> and/or <outfile> can be \"-\", which means stdin/stdout.\n"
            "\n" "RECOMMENDED:\n" "    lame -V2 input.wav output.mp3\n" "\n", ProgramName);
    fprintf(fp,
            "OPTIONS:\n"
            "    -b bitrate      set the bitrate, default 128 kbps\n"
            "    -h              higher quality, but a little slower.\n"
            "    -f              fast mode (lower quality)\n"
            "    -V n            quality setting for VBR.  default n=%i\n"
            "                    0=high quality,bigger files. 9.999=smaller files\n",
            lame_get_VBR_q(gfp));
    fprintf(fp,
            "    --preset type   type must be \"medium\", \"standard\", \"extreme\", \"insane\",\n"
            "                    or a value for an average desired bitrate and depending\n"
            "                    on the value specified, appropriate quality settings will\n"
            "                    be used.\n"
            "                    \"--preset help\" gives more info on these\n" "\n");
    fprintf(fp,
#if defined(WIN32)
            "    --priority type  sets the process priority\n"
            "                     0,1 = Low priority\n"
            "                     2   = normal priority\n"
            "                     3,4 = High priority\n" "\n"
#endif
#if defined(__OS2__)
            "    --priority type  sets the process priority\n"
            "                     0 = Low priority\n"
            "                     1 = Medium priority\n"
            "                     2 = Regular priority\n"
            "                     3 = High priority\n"
            "                     4 = Maximum priority\n" "\n"
#endif
            "    --help id3      ID3 tagging related options\n" "\n"
            DEV_HELP(
            "    --help dev      developer options\n" "\n"
            )
            "    --longhelp      full list of options\n" "\n"
            "    --license       print License information\n\n"
            );

    return 0;
}

/************************************************************************
*
* usage
*
* PURPOSE:  Writes command line syntax to the file specified by fp
*
************************************************************************/

static void
wait_for(FILE * const fp, int lessmode)
{
    if (lessmode) {
        fflush(fp);
        getchar();
    }
    else {
        fprintf(fp, "\n");
    }
    fprintf(fp, "\n");
}

static void
help_id3tag(FILE * const fp)
{
    fprintf(fp,
            "  ID3 tag options:\n"
            "    --tt <title>    audio/song title (max 30 chars for version 1 tag)\n"
            "    --ta <artist>   audio/song artist (max 30 chars for version 1 tag)\n"
            "    --tl <album>    audio/song album (max 30 chars for version 1 tag)\n"
            "    --ty <year>     audio/song year of issue (1 to 9999)\n"
            "    --tc <comment>  user-defined text (max 30 chars for v1 tag, 28 for v1.1)\n");
    fprintf(fp,
            "    --tn <track[/total]>   audio/song track number and (optionally) the total\n"
            "                           number of tracks on the original recording. (track\n"
            "                           and total each 1 to 255. just the track number\n"
            "                           creates v1.1 tag, providing a total forces v2.0).\n");
    fprintf(fp,
            "    --tg <genre>    audio/song genre (name or number in list)\n"
            "    --ti <file>     audio/song albumArt (jpeg/png/gif file, v2.3 tag)\n"
            "    --tv <id=value> user-defined frame specified by id and value (v2.3 tag)\n"
            "                    syntax: --tv \"TXXX=description=content\"\n"
            );
    fprintf(fp,
            "    --add-id3v2     force addition of version 2 tag\n"
            "    --id3v1-only    add only a version 1 tag\n"
            "    --id3v2-only    add only a version 2 tag\n"
#ifdef ID3TAGS_EXTENDED
            "    --id3v2-utf16   add following options in unicode text encoding\n"
            "    --id3v2-latin1  add following options in latin-1 text encoding\n"
#endif
            "    --space-id3v1   pad version 1 tag with spaces instead of nulls\n"
            "    --pad-id3v2     same as '--pad-id3v2-size 128'\n"
            "    --pad-id3v2-size <value> adds version 2 tag, pad with extra <value> bytes\n"
            "    --genre-list    print alphabetically sorted ID3 genre list and exit\n"
            "    --ignore-tag-errors  ignore errors in values passed for tags\n" "\n"
            );
    fprintf(fp,
            "    Note: A version 2 tag will NOT be added unless one of the input fields\n"
            "    won't fit in a version 1 tag (e.g. the title string is longer than 30\n"
            "    characters), or the '--add-id3v2' or '--id3v2-only' options are used,\n"
            "    or output is redirected to stdout.\n"
            );
}

static void
help_developer_switches(FILE * const fp)
{
    if ( !internal_opts_enabled ) {
    fprintf(fp,
            "    Note: Almost all of the following switches aren't available in this build!\n\n"
            );
    }
    fprintf(fp,
            "  ATH related:\n"
            "    --noath         turns ATH down to a flat noise floor\n"
            "    --athshort      ignore GPSYCHO for short blocks, use ATH only\n"
            "    --athonly       ignore GPSYCHO completely, use ATH only\n"
            "    --athtype n     selects between different ATH types [0-4]\n"
            "    --athlower x    lowers ATH by x dB\n"
            );
    fprintf(fp,
            "    --athaa-type n  ATH auto adjust: 0 'no' else 'loudness based'\n"
/** OBSOLETE "    --athaa-loudapprox n   n=1 total energy or n=2 equal loudness curve\n"*/
            "    --athaa-sensitivity x  activation offset in -/+ dB for ATH auto-adjustment\n"
            "\n");
    fprintf(fp,
            "  PSY related:\n"
            "    --short         use short blocks when appropriate\n"
            "    --noshort       do not use short blocks\n"
            "    --allshort      use only short blocks\n"
            );
    fprintf(fp,
            "(1) --temporal-masking x   x=0 disables, x=1 enables temporal masking effect\n"
            "    --nssafejoint   M/S switching criterion\n"
            "    --nsmsfix <arg> M/S switching tuning [effective 0-3.5]\n"
            "(2) --interch x     adjust inter-channel masking ratio\n"
            "    --ns-bass x     adjust masking for sfbs  0 -  6 (long)  0 -  5 (short)\n"
            "    --ns-alto x     adjust masking for sfbs  7 - 13 (long)  6 - 10 (short)\n"
            "    --ns-treble x   adjust masking for sfbs 14 - 21 (long) 11 - 12 (short)\n"
            );
    fprintf(fp,
            "    --ns-sfb21 x    change ns-treble by x dB for sfb21\n"
            "    --shortthreshold x,y  short block switching threshold,\n"
            "                          x for L/R/M channel, y for S channel\n"
            "    -Z [n]          always do calculate short block maskings\n");
    fprintf(fp,
            "  Noise Shaping related:\n"
            "(1) --substep n     use pseudo substep noise shaping method types 0-2\n"
            "(1) -X n[,m]        selects between different noise measurements\n"
            "                    n for long block, m for short. if m is omitted, m = n\n"
            " 1: CBR, ABR and VBR-old encoding modes only\n"
            " 2: ignored\n"
           );
}

int
long_help(const lame_global_flags * gfp, FILE * const fp, const char *ProgramName, int lessmode)
{                       /* print long syntax help */
    lame_version_print(fp);
    fprintf(fp,
            "usage: %s [options] <infile> [outfile]\n"
            "\n"
            "    <infile> and/or <outfile> can be \"-\", which means stdin/stdout.\n"
            "\n" "RECOMMENDED:\n" "    lame -V2 input.wav output.mp3\n" "\n", ProgramName);
    fprintf(fp,
            "OPTIONS:\n"
            "  Input options:\n"
            "    --scale <arg>   scale input (multiply ׮�￿���￾��ƭy�NY�
\���
H�
��
H[YW�]��[\ܘ[
ٜ[�ݘ[YH�H�
N��Q���T��S
����[�H�B���Q���T��S
���Y�Z����B�[YW�]�ۜ��[�Jٜ[YW�]�ۜ��[�Jٜ
H�N��Q���T��S�U������ٚ^�B�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�
��
H[YW�]�ٚ^
ٜ��Wݘ[YJN��Q���T��S�U�������\��B�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
H[��H
[�
H
��Wݘ[YH
�
NY�
�L̊B��HL̎Y�
���B��H�Y�
�
B����[YW�]�ۜ��[�Jٜ[YW�]�ۜ��[�Jٜ
H
��JNB���Q���T��S�U������[ȊB�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
H[��H
[�
H
��Wݘ[YH
�
NY�
�L̊B��HL̎Y�
���B��H�Y�
�
B����[YW�]�ۜ��[�Jٜ[YW�]�ۜ��[�Jٜ
H
�
JNB���Q���T��S�U�������X�H�B�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
H[��H
[�
H
��Wݘ[YH
�
NY�
�L̊B��HL̎Y�
���B��H�Y�
�
B����[YW�]�ۜ��[�Jٜ[YW�]�ۜ��[�Jٜ
H
�M
JNB���Q���T��S�U������٘��H�B�ʈ��H�\]X�H��[�I�ܚY��[�K�
���٘��H�X��Y\����[�����X�H�܈٘��H
�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
H[��H
[�
H
��Wݘ[YH
�
NY�
�L̊B��HL̎Y�
���B��H�Y�
�
B����[YW�]�ۜ��[�Jٜ[YW�]�ۜ��[�Jٜ
H
��
JNB���Q���T��S�U����[�H�Hʝ��[^
�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�[YW�]�[�Jٜ
��
H��Wݘ[YJN��Q���T��S�U�����ܝ�\���B���N[��H�����^\���Y�	Y��	�	�JNY�
�OHJHHHB�
��
H[YW�]�ܝ��\��
ٜJNB��Q���T��S�U����X\�[���\��Hʝ��[^
�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�
��
H[YW�]�\�[���\�ٜ
��
H��Wݘ[YJN��Q���T��S�U����X\�[���\��ܝ�Hʝ��[^
�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�
��
H[YW�]�\�[���\��ܝ
ٜ
��
H��Wݘ[YJN��Q���T��S�U����]���H�Hʝ��[^
�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�
��
H[YW�]����Jٜ
��
H��Wݘ[YJN��Q���T��S
����\�][�H�Hʝ��[^
�
��
H[YW�]��\�ۛ�[�Jٜ
N��Q���T��S�U�������\�B�\���H�[��[YJ�[��^\��	�[�ݘ[YJNY�
\���
B�
��
H[YW�]�X��\
ٜ[�ݘ[YJN��Q���T��S�U����ؙ�[��Hʝ��[^
�\���H�[��[YJ�[��^\��	�[�ݘ[YJNY�
\���
H�
��
H[YW�]�X�����[�ٜ[�ݘ[YJN��Q���T��S
�ٜ�[H�Hʝ��[^
�
��
H[YW�]���[JٜJN��Q���T��S
����B�
��
H[YW�]ۛ�
ٜJN��Q���T��S
�]ۛH�B�
��
H[YW�]�ۛJٜJN��Q���T��S
�]�ܝ�B�
��
H[YW�]��ܝ
ٜJN��Q���T��S�U����]�\��B�\���H���U�[YJ�[��^\��	���Wݘ[YJNY�
\���
B�
��
H[YW�]��\�ٜ
��
H��Wݘ[YJN��Q���T��S�U����]\H�B�\���H�[��[YJ�[��^\��	�[�ݘ[YJNY�
\���
B�
��
H[YW�]�\Jٜ[�ݘ[YJN��Q���T��S�U����]XK]\H�Hʈ�]��܈]�[�[�����H
�ʈۘ���N���K���ؙ\�Β�ۋ[��ٙ�
�\���H�[��[YJ�[��^\��	�[�ݘ[YJNY�
\���
B�
��
H[YW�]�XW�\Jٜ[�ݘ[YJN�ʈ����ٙ�[���ۈ
���Q���T��S�U����X�Y��[H�Hʈ�]��܈]�[�[�����H
�ʈ�[H�[YH��[�X�Y�[���[�����X�Y��[J�^\�����Y�
X\��ۛܙY
H\��ܗ��[���\Έ[��X�ۚ^�Y�[ۈKI\������[S�[YK�[�N�]\��LNB�\��ۛܙYHB���H
�\����B�[��[H

�H
��[��HOH	�	���H��Wݘ[YHH[�[�ݘ[YHH\��H
��[���[���^\����]�
���	�΂�\���HN��]�

�\����	�΂�
��
H[YW�]��Jٜ�T�S���XZ����	�΂�
��
H[YW�]��JٜPS�S��S
N��XZ����	ى΂�[YW�]ٛܘ���ٜJN
��
H[YW�]��Jٜ����T�S���XZ����	ډ΂�[YW�]ٛܘ���ٜ
N
��
H[YW�]��Jٜ����T�S���XZ����	�΂�
��
H[YW�]��JٜSӓ���XZ����	�΂�
��
H[YW�]��JٜSӓ�
��
H[YW�]��W�Y�
ٜ�N
��
H[YW�]��WܚY�
ٜ
N��XZ����	܉΂�
��
H[YW�]��JٜSӓ�
��
H[YW�]��W�Y�
ٜ
N
��
H[YW�]��WܚY�
ٜ�N��XZ����	�Έʈ�YH\�ډ����[YW�]ٛܘ���ٜ
N
��
H[YW�]��Jٜ����T�S���XZ��Y�][��\��ܗ��[���\Έ[H[�H]\��H�ًڋ��܈��	\������[S�[YK�\���]\��LNB���XZ�����	Չ΂�\���H���U�[YJ���\��	���Wݘ[YJNY�
\���
Hʈ��[�����Y�][��[�[YK�
�Y�
[YW�]Ր��ٜ
HOH������B�[YW�]Ր��ٜ����Y�][
N[YW�]Ր���X[]Jٜ
��
H��Wݘ[YJNB���XZ����	݉΂�ʈ��[�����Y�][��[�[YK�
�Y�
[YW�]Ր��ٜ
HOH������B�[YW�]Ր��ٜ����Y�][
N��XZ�����	�΂�\���H�[��[YJ�H�\��	�[�ݘ[YJNY�
\���
H�
��
H[YW�]�X[]Jٜ[�ݘ[YJN��XZ����	ى΂�
��
H[YW�]�X[]Jٜ���XZ����	�΂�
��
H[YW�]�X[]Jٜ�N��XZ�����	�΂�\���H���U�[YJ�ȋ\��	���Wݘ[YJNY�
\���
H��Wݘ[YHH
[�
H
��Wݘ[YH
�
��Wݘ[YHHNL��K�L��K�L
H
��JN�ؘ[ܙXY\��[�]�[\\�]HH
[�
Y��Wݘ[YN
��
H[YW�]���[\\�]Jٜ
[�
Y��Wݘ[YJNB���XZ����	؉΂�\���H�[��[YJ���\��	�[�ݘ[YJNY�
\���
H[YW�]؜�]Jٜ[�ݘ[YJN[YW�]Ր���[�ؚ]�]W���ٜ[YW�]؜�]Jٜ
JNB���XZ����	Љ΂�\���H�[��[YJ���\��	�[�ݘ[YJNY�
\���
H[YW�]Ր���^ؚ]�]W���ٜ[�ݘ[YJNB���XZ����	щ΂�[YW�]Ր���\��[�ٜJN��XZ����	�Έʈ۝ܚ]H���Y��
��
H[YW�]ؕܚ]U���Y�ٜ
N�ؘ[�X�\��\��W�]��XY\�HN��XZ����	�Έʈ�ܚ]H���Y��
��
H[YW�]ؕܚ]U���Y�ٜJN��\�Y�HN�ؘ[�X�\��\��W�]��XY\�H��XZ����	܉Έʈ�ܘ��]��[�]�[H
���Y�[�Y
P�ӑ�SJB�\��ܗ��[���
����S�ΈX�ۙ�[HX^HYۛܙH\�[�\��ܛH��Z��ۈH[�]������\[H��X�ۙ�[HY�\�\�H�؛[K���N��Y���ؘ[ܙXY\��[�]ٛܛX]Hٗܘ]����XZ����	�Έʈ�ܘ��]H�\[����ؘ[ܙXY\���\�]\�HN��XZ����	�Έʈ
��\��ܗ���X�[ێ�Yܘ��[��ܛX][ۈ���X[H
�[YW�]���ܗ���X�[ۊٜJN��XZ����	�Έʈ]]�۝�\�[�]�[H����\�[��[ۛ�H�܈[ۛ�\�[��[���]]�۝�\�HN
��
H[YW�]��JٜSӓ���XZ����	�Έʊ��
H[YW�]���Y���ܝ
ٜH
N����	�Έʛ[YW�]��\���\JٜLJN[YW�]�Y�\���\JٜLJN��\��ܗ��[������S�ΈIX�\�؜�]K������XZ����	�΂��ؘ[�W�ۙ�Y˜�[�HN��XZ����	�΂�ʈ^\�[Y[�[�]�V��HY��\��\\�و]X[��\\�H\�H�����[][�X�H�[�\����^H�������\���\����[B�
�[�N[��H����\���Y	Y�	�	�JNY�
�OHJHHHB�\���HNY�
[�\��[��[�X�Y
H[YW�]�X[���
ٜ
N[YW�]�X[����ܝ
ٜJNB�B���XZ����	�΂�[YW�]�\�[Y[�[JٜJN��XZ����	։΂�ʈ^\�[Y[�[�]�V���
�[��HN\���H����\���Y�	��NʚY�
[�\��[��[�X�Y
J�[YW�]�\�[Y[�[�ٜ�NB�B���XZ����	�΂�\���HN��]�

�\����	ۉ΂�[YW�]�\\��ٜ
N��XZ����	�΂�[YW�]�\\��ٜJN��XZ����	�΂�[YW�]�\\��ٜ���XZ��Y�][��\��ܗ��[���\ΈYH[\]\��H�����	\������[S�[YK\���]\��LNB���XZ����	�΂�[YW�]��\�Y�
ٜJN��XZ����	�΂�[YW�]��Y��[
ٜ
N��XZ�����	�΂�ۙ�[
ٜ�����[S�[YKʈT�S�OS����N�]\��LN�Y�][��\��ܗ��[���\Έ[��X�ۚ^�Y�[ۈIX������[S�[YK��]\��LNB�Y�
\���
HY�
\��OH�[�B��[�H���ʈ��[ܙH����[�
�[��
�N�ʈ�\\���\�
�\��H��\���HB�B�B�B�[�Y�
��\
HY�

�[Wۛ�\OH�S
H	��
�[�ۛ�\
��[Wۛ�\
JH����J��\��]���ۛ�\
�K\�ݖ�KU�V
�JN[�]ٚ[HHNB�[�ʈ���K�[�����[HY��[�]H[����X�
�\��ܗ��[���
�\��܎�	ۛ�\�[ۉˈ�[�����[H����[���\�[ۋܗ����[�]�H^�YYX^[][H�[X�\�و[�]�[\��܈H��\�[ۗ��N
��[Wۛ�\HLN�]\��LNB�B�[�ʈ�ܛX[�[ۜΈ[�]�[H�]]�[WK[��Z]\�ۙH���HH	���܈�[���
�Y�
[�]�HOH	�	�����J[�]\�ݖ�KU�V
�JN[�]ٚ[HHNB�[�Y�
�]�HOH	�	������J�]\�ݖ�KU�V
�JN[�\��ܗ��[���\Έ^��\��\������[S�[YK\�ݖ�JN�]\��LNB�B�B�B�Hʈ�ݙ\�\��
��Y�
Z[�]ٚ[JH\�����W�ː���Wٜ���[S�[YJN�]\��LNB��Y�
[YW�]�X�W��Jٜ
H	���[�ۛ�\�
H\��ܗ��[����X�[�][ۈو��\[�X�H���ܝYW��N�]\��LNB��Y�
[�]�HOH	��Y�
�ؘ[�W�ۙ�Y˜�[�OH
H�ʈ\��Y��ݙ\��[HY�][�Z]�[��
��ؘ[�W�ۙ�Y˜�[�HNB�B���Y���̂�[����ۙњ[S�[YJ[�]
N��Y���Y�
�]�HOH	�	��ʈ��^X��]\�܈�[H
�Y�
�[�ۛ�\�
H�ʈ[���و��\[��H
�����J�]�\�U�V
N�]�U�VHH	�	�ʈ�]]�\��Y[ۙH��XHK[�Y\�]�\��Y[�
�B�[�Y�
[�]�HOH	��ʈY�[�]\��[�Y�][�]\���
����J�]�H�NB�[��\������^H[YW�]�X�W��Jٜ
H���������\ȎY�
��\�]S�]
[�]�\��^�]
HOH
H�]\��LNB�B�B��ʈ��\�[�X�Y�HY�][
�Y�
[�ܙ\^Y�[�B�[YW�]ٚ[��\^Q�[�ٜJN�ʈ\��H���Y����\[�\�H���Y�\�H�ܘ�
�Y�
��\	��[YW�]ؕܚ]U���Y�ٜ
H	����\�Y�OH
H���W��[�����N�\��[�����[��[���Y����][�\��\�\��K[��\��N[YW�]ؕܚ]U���Y�ٜ
NB��ʈ�YH�[H�[ۜ���[�Y���
�Y�
�]�HOH	��
��
H[YW�]ؕܚ]U���Y�ٜ
N�ʈ\��ٙ����Y��B��ʈY�\��Y��^X�H�X��H[�]\�\��X��[H�[YH
�Y�
�ؘ[ܙXY\��[�]ٛܛX]OHٗ��ۛ��B��ؘ[ܙXY\��[�]ٛܛX]H�[[�[YW��\J[�]
N���JY�[�YU�W��P�Y�[�YSRQ��Q�B�Y�
\�\Y��[WٛܛX]
�ؘ[ܙXY\��[�]ٛܛX]
JH\��ܗ��[���\��܎�X�\�[YH���\[Y�\����X�[�ʈ�ܝ��N�]\��LNB���Y���ʈY�][�\��܈�[X�\�و�[��[��Y�
]]�۝�\�
B�
��
H[YW�]۝[W�[��[�ٜ�N[�Y�
Sӓ�OH[YW�]��Jٜ
JB�
��
H[YW�]۝[W�[��[�ٜJN[��
��
H[YW�]۝[W�[��[�ٜ�N�Y�
[YW�]ٜ�YWٛܛX]
ٜ
JHY�
[YW�]؜�]Jٜ
H[YW�]؜�]Jٜ
H��
H\��ܗ��[����܈��YH�ܛX]�X��HH�]�]H�]�[�[��؜���N\��ܗ��[����HX��]�]O��[ۗ��N�]\��LNB�B�Y�
�[Wۛ�\OH�S
B�
��[Wۛ�\H�[�ۛ�\�]\��B���]X�[����[���\�݊�\�����\���\�݋[��B�[�\��HY�
��OH
H�]\��\��\�ݖ����HH�[XH��܈
�H[�][�YH�[H
\�X�
���JH�ʈ�\�[��
�
���B�Y�

���OH	����ʈ\�][�Y\��Y[���][�YHN
���B�Y�

���OH	�	��ʈ[�و��[���XX�Y
���XZ��B�ʈ����Y���[��و�YH\��Y[�
�Y�
\���H\�ݖ����HH��B�ʈ����܈[�و\��Y[�Z]\�[�و��[���[��܈][�H
��܊����OH	�	�
���HY�
][�Y
HY�

���OH	����ʈ[�و][�][ۈ�XX�Y
�
����H	�	����XZ��B�B�[�Y�
\�X�
���JH�ʈ\�[Y]\��\�]܈�XX�Y
�
����H	�	����XZ��B�B�B�B��]\��\��B���]X�[��Y\����݊[�\���\���\�݋[�������\�������݋[��B�[�NY�
\���
H����ݖ�HH\�ݖ�NY�
�����JH�����HNB��܈
HHN�H\����JH[��H�����
�HHNY�
��H����ݖڗHH\�ݖ�NB�B��]\��\��
������HNB����Y�P�Q�]X����[\��݊[�\���\���\�݊B�[�N�܈
HH�H\����JH�[���Y��\����K\�ݖ�JNB�B���Y����[�\�����[YW�ٜ[�\���\�
��\�݋�\�
����[�]�\�
�����]�\�
����\��][�
��[Wۛ�\
B��\�
�����ݖ�L�K
���[�������]��H[YW�][���SQS��N�����H��[���\�݊������݋[Y[��ۗ������݊JN�����HY\����݊\��\�݋���������݋[Y[��ۗ������݊JN��Y�P�Q[\��݊���������݊N��Y���]H\������ٜ���������݋[�]�]��\��]�[Wۛ�\
N��YJ��N�]\���]B��ʈ[�و\������