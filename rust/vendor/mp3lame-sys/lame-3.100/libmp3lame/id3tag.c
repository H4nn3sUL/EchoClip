/*
 * id3tag.c -- Write ID3 version 1 and 2 tags.
 *
 * Copyright (C) 2000 Don Melton
 * Copyright (C) 2011-2017 Robert Hegemann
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
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA.
 */

/*
 * HISTORY: This source file is part of LAME (see http://www.mp3dev.org)
 * and was originally adapted by Conrad Sanderson <c.sanderson@me.gu.edu.au>
 * from mp3info by Ricardo Cerqueira <rmc@rccn.net> to write only ID3 version 1
 * tags.  Don Melton <don@blivet.com> COMPLETELY rewrote it to support version
 * 2 tags and be more conformant to other standards while remaining flexible.
 *
 * NOTE: See http://id3.org/ for more information about ID3 tag formats.
 */

/* $Id: id3tag.c,v 1.80 2017/08/28 15:39:51 robert Exp $ */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifdef STDC_HEADERS
# include <stddef.h>
# include <stdlib.h>
# include <string.h>
# include <ctype.h>
#else
# ifndef HAVE_STRCHR
#  define strchr index
#  define strrchr rindex
# endif
char   *strchr(), *strrchr();
# ifndef HAVE_MEMCPY
#  define memcpy(d, s, n) bcopy ((s), (d), (n))
# endif
#endif


#include "lame.h"
#include "machine.h"
#include "encoder.h"
#include "id3tag.h"
#include "lame_global_flags.h"
#include "util.h"
#include "bitstream.h"


static const char *const genre_names[] = {
    /*
     * NOTE: The spelling of these genre names is identical to those found in
     * Winamp and mp3info.
     */
    "Blues", "Classic Rock", "Country", "Dance", "Disco", "Funk", "Grunge",
    "Hip-Hop", "Jazz", "Metal", "New Age", "Oldies", "Other", "Pop", "R&B",
    "Rap", "Reggae", "Rock", "Techno", "Industrial", "Alternative", "Ska",
    "Death Metal", "Pranks", "Soundtrack", "Euro-Techno", "Ambient", "Trip-Hop",
    "Vocal", "Jazz+Funk", "Fusion", "Trance", "Classical", "Instrumental",
    "Acid", "House", "Game", "Sound Clip", "Gospel", "Noise", "Alternative Rock",
    "Bass", "Soul", "Punk", "Space", "Meditative", "Instrumental Pop",
    "Instrumental Rock", "Ethnic", "Gothic", "Darkwave", "Techno-Industrial",
    "Electronic", "Pop-Folk", "Eurodance", "Dream", "Southern Rock", "Comedy",
    "Cult", "Gangsta", "Top 40", "Christian Rap", "Pop/Funk", "Jungle",
    "Native US", "Cabaret", "New Wave", "Psychedelic", "Rave",
    "Showtunes", "Trailer", "Lo-Fi", "Tribal", "Acid Punk", "Acid Jazz",
    "Polka", "Retro", "Musical", "Rock & Roll", "Hard Rock", "Folk",
    "Folk-Rock", "National Folk", "Swing", "Fast Fusion", "Bebob", "Latin",
    "Revival", "Celtic", "Bluegrass", "Avantgarde", "Gothic Rock",
    "Progressive Rock", "Psychedelic Rock", "Symphonic Rock", "Slow Rock",
    "Big Band", "Chorus", "Easy Listening", "Acoustic", "Humour", "Speech",
    "Chanson", "Opera", "Chamber Music", "Sonata", "Symphony", "Booty Bass",
    "Primus", "Porn Groove", "Satire", "Slow Jam", "Club", "Tango", "Samba",
    "Folklore", "Ballad", "Power Ballad", "Rhythmic Soul", "Freestyle", "Duet",
    "Punk Rock", "Drum Solo", "A Cappella", "Euro-House", "Dance Hall",
    "Goa", "Drum & Bass", "Club-House", "Hardcore", "Terror", "Indie",
    "BritPop", "Negerpunk", "Polsk Punk", "Beat", "Christian Gangsta",
    "Heavy Metal", "Black Metal", "Crossover", "Contemporary Christian",
    "Christian Rock", "Merengue", "Salsa", "Thrash Metal", "Anime", "JPop",
    "SynthPop"
};

#define GENRE_NAME_COUNT \
    ((int)(sizeof genre_names / sizeof (const char *const)))

static const int genre_alpha_map[] = {
    123, 34, 74, 73, 99, 20, 40, 26, 145, 90, 116, 41, 135, 85, 96, 138, 89, 0,
    107, 132, 65, 88, 104, 102, 97, 136, 61, 141, 32, 1, 112, 128, 57, 140, 2,
    139, 58, 3, 125, 50, 22, 4, 55, 127, 122, 120, 98, 52, 48, 54, 124, 25, 84,
    80, 115, 81, 119, 5, 30, 36, 59, 126, 38, 49, 91, 6, 129, 79, 137, 7, 35,
    100, 131, 19, 33, 46, 47, 8, 29, 146, 63, 86, 71, 45, 142, 9, 77, 82, 64,
    133, 10, 66, 39, 11, 103, 12, 75, 134, 13, 53, 62, 109, 117, 23, 108, 92,
    67, 93, 43, 121, 15, 68, 14, 16, 76, 87, 118, 17, 78, 143, 114, 110, 69, 21,
    111, 95, 105, 42, 37, 24, 56, 44, 101, 83, 94, 106, 147, 113, 18, 51, 130,
    144, 60, 70, 31, 72, 27, 28
};

#define GENRE_ALPHA_COUNT ((int)(sizeof genre_alpha_map / sizeof (int)))

#define GENRE_INDEX_OTHER 12


#define FRAME_ID(a, b, c, d) \
    ( ((unsigned long)(a) << 24) \
    | ((unsigned long)(b) << 16) \
    | ((unsigned long)(c) <<  8) \
    | ((unsigned long)(d) <<  0) )

typedef enum UsualStringIDs { ID_TITLE = FRAME_ID('T', 'I', 'T', '2')
        , ID_ARTIST = FRAME_ID('T', 'P', 'E', '1')
        , ID_ALBUM = FRAME_ID('T', 'A', 'L', 'B')
        , ID_GENRE = FRAME_ID('T', 'C', 'O', 'N')
        , ID_ENCODER = FRAME_ID('T', 'S', 'S', 'E')
        , ID_PLAYLENGTH = FRAME_ID('T', 'L', 'E', 'N')
        , ID_COMMENT = FRAME_ID('C', 'O', 'M', 'M') /* full text string */
} UsualStringIDs;

typedef enum NumericStringIDs { ID_DATE = FRAME_ID('T', 'D', 'A', 'T') /* "ddMM" */
        , ID_TIME = FRAME_ID('T', 'I', 'M', 'E') /* "hhmm" */
        , ID_TPOS = FRAME_ID('T', 'P', 'O', 'S') /* '0'-'9' and '/' allowed */
        , ID_TRACK = FRAME_ID('T', 'R', 'C', 'K') /* '0'-'9' and '/' allowed */
        , ID_YEAR = FRAME_ID('T', 'Y', 'E', 'R') /* "yyyy" */
} NumericStringIDs;

typedef enum MiscIDs { ID_TXXX = FRAME_ID('T', 'X', 'X', 'X')
        , ID_WXXX = FRAME_ID('W', 'X', 'X', 'X')
        , ID_SYLT = FRAME_ID('S', 'Y', 'L', 'T')
        , ID_APIC = FRAME_ID('A', 'P', 'I', 'C')
        , ID_GEOB = FRAME_ID('G', 'E', 'O', 'B')
        , ID_PCNT = FRAME_ID('P', 'C', 'N', 'T')
        , ID_AENC = FRAME_ID('A', 'E', 'N', 'C')
        , ID_LINK = FRAME_ID('L', 'I', 'N', 'K')
        , ID_ENCR = FRAME_ID('E', 'N', 'C', 'R')
        , ID_GRID = FRAME_ID('G', 'R', 'I', 'D')
        , ID_PRIV = FRAME_ID('P', 'R', 'I', 'V')
        , ID_USLT = FRAME_ID('U', 'S', 'L', 'T') /* full text string */
        , ID_USER = FRAME_ID('U', 'S', 'E', 'R') /* full text string */
        , ID_PCST = FRAME_ID('P', 'C', 'S', 'T') /* iTunes Podcast indicator, only presence important */
        , ID_WFED = FRAME_ID('W', 'F', 'E', 'D') /* iTunes Podcast URL as TEXT FRAME !!! violates standard */
} MiscIDs;


static int
frame_id_matches(int id, int mask)
{
    int     result = 0, i, window = 0xff;
    for (i = 0; i < 4; ++i, window <<= 8) {
        int const mw = (mask & window);
        int const iw = (id & window);
        if (mw != 0 && mw != iw) {
            result |= iw;
        }
    }
    return result;
}

static int
isFrameIdMatching(int id, int mask)
{
    return frame_id_matches(id, mask) == 0 ? 1 : 0;
}

static int
test_tag_spec_flags(lame_internal_flags const *gfc, unsigned int tst)
{
    return (gfc->tag_spec.flags & tst) != 0u ? 1 : 0;
}

#if 0
static void
debug_tag_spec_flags(lame_internal_flags * gfc, const char* info)
{
    MSGF(gfc, "%s\n", info);
    MSGF(gfc, "CHANGED_FLAG  : %d\n", test_tag_spec_flags(gfc, CHANGED_FLAG )); 
    MSGF(gfc, "ADD_V2_FLAG   : %d\n", test_tag_spec_flags(gfc, ADD_V2_FLAG  )); 
    MSGF(gfc, "V1_ONLY_FLAG  : %d\n", test_tag_spec_flags(gfc, V1_ONLY_FLAG )); 
    MSGF(gfc, "V2_ONLY_FLAG  : %d\n", test_tag_spec_flags(gfc, V2_ONLY_FLAG )); 
    MSGF(gfc, "SPACE_V1_FLAG : %d\n", test_tag_spec_flags(gfc, SPACE_V1_FLAG)); 
    MSGF(gfc, "PAD_V2_FLAG   : %d\n", test_tag_spec_flags(gfc, PAD_V2_FLAG  )); 
}
#endif

static int
is_lame_internal_flags_null(lame_t gfp)
{
    return (gfp && gfp->internal_flags) ? 0 : 1;
}

static int
id3v2_add_ucs2_lng(lame_t gfp, uint32_t frame_id, unsigned short const *desc, unsigned short const *text);
static int
id3v2_add_latin1_lng(lame_t gfp, uint32_t frame_id, char const *desc, char const *text);


static void
copyV1ToV2(lame_t gfp, int frame_id, char const *s)
{
    lame_internal_flags *gfc = gfp != 0 ? gfp->internal_flags : 0;
    if (gfc != 0) {
        unsigned int flags = gfc->tag_spec.flags;
        id3v2_add_latin1_lng(gfp, frame_id, 0, s);
        gfc->tag_spec.flags = flags;
#if 0
        debug_tag_spec_flags(gfc, "copyV1ToV2");
#endif
    }
}


static void
id3v2AddLameVersion(lame_t gfp)
{
    char    buffer[1024];
    const char *b = get_lame_os_bitness();
    const char *v = get_lame_version();
    const char *u = get_lame_url();
    const size_t lenb = strlen(b);

    if (lenb > 0) {
        sprintf(buffer, "LAME %s version %s (%s)", b, v, u);
    }
    else {
        sprintf(buffer, "LAME version %s (%s)", v, u);
    }
    copyV1ToV2(gfp, ID_ENCODER, buffer);
}

static void
id3v2AddAudioDuration(lame_t gfp, double ms)
{
    SessionConfig_t const *const cfg = &gfp->internal_flags->cfg; /* caller checked pointers */
    char    buffer[1024];
    double const max_ulong = MAX_U_32_NUM;
    unsigned long playlength_ms;

    ms *= 1000;
    ms /= cfg->samplerate_in;
    if (ms > max_ulong) {
        playlength_ms = max_ulong;
    }
    else if (ms < 0) {
        playlength_ms = 0;
    }
    else {
        playlength_ms = ms;
    }
    sprintf(buffer, "%lu", playlength_ms);
    copyV1ToV2(gfp, ID_PLAYLENGTH, buffer);
}

void
id3tag_genre_list(void (*handler) (int, const char *, void *), void *cookie)
{
    if (handler) {
        int     i;
        for (i = 0; i < GENRE_NAME_COUNT; ++i) {
            if (i < GENRE_ALPHA_COUNT) {
                int     j = genre_alpha_map[i];
                handler(j, genre_names[j], cookie);
            }
        }
    }
}

#define GENRE_NUM_UNKNOWN 255



void
id3tag_init(lame_t gfp)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    free_id3tag(gfc);
    memset(&gfc->tag_spec, 0, sizeof gfc->tag_spec);
    gfc->tag_spec.genre_id3v1 = GENRE_NUM_UNKNOWN;
    gfc->tag_spec.padding_size = 128;
    id3v2AddLameVersion(gfp);
}



void
id3tag_add_v2(lame_t gfp)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    gfc->tag_spec.flags &= ~V1_ONLY_FLAG;
    gfc->tag_spec.flags |= ADD_V2_FLAG;
}

void
id3tag_v1_only(lame_t gfp)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    gfc->tag_spec.flags &= ~(ADD_V2_FLAG | V2_ONLY_FLAG);
    gfc->tag_spec.flags |= V1_ONLY_FLAG;
}

void
id3tag_v2_only(lame_t gfp)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    gfc->tag_spec.flags &= ~V1_ONLY_FLAG;
    gfc->tag_spec.flags |= V2_ONLY_FLAG;
}

void
id3tag_space_v1(lame_t gfp)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    gfc->tag_spec.flags &= ~V2_ONLY_FLAG;
    gfc->tag_spec.flags |= SPACE_V1_FLAG;
}

void
id3tag_pad_v2(lame_t gfp)
{
    id3tag_set_pad(gfp, 128);
}

void
id3tag_set_pad(lame_t gfp, size_t n)
{
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return;
    }
    gfc = gfp->internal_flags;
    gfc->tag_spec.flags &= ~V1_ONLY_FLAG;
    gfc->tag_spec.flags |= PAD_V2_FLAG;
    gfc->tag_spec.flags |= ADD_V2_FLAG;
    gfc->tag_spec.padding_size = (unsigned int)n;
}

static int
hasUcs2ByteOrderMarker(unsigned short bom)
{
    if (bom == 0xFFFEu || bom == 0xFEFFu) {
        return 1;
    }
    return 0;
}


static unsigned short
swap_bytes(unsigned short w)
{
    return (0xff00u & (w << 8)) | (0x00ffu & (w >> 8));
}


static unsigned short
toLittleEndian(unsigned short bom, unsigned short c)
{
    if (bom == 0xFFFEu) {
        return swap_bytes(c);
    }
    return c;
}

static unsigned short
fromLatin1Char(const unsigned short* s, unsigned short c)
{
    if (s[0] == 0xFFFEu) {
        return swap_bytes(c);
    }
    return c;
}


static  size_t
local_strdup(char **dst, const char *src)
{
    if (dst == 0) {
        return 0;
    }
    free(*dst);
    *dst = 0;
    if (src != 0) {
        size_t  n;
        for (n = 0; src[n] != 0; ++n) { /* calc src string length */
        }
        if (n > 0) {    /* string length without zero termination */
            assert(sizeof(*src) == sizeof(**dst));
            *dst = lame_calloc(char, n + 1);
            if (*dst != 0) {
                memcpy(*dst, src, n * sizeof(**dst));
                (*dst)[n] = 0;
                return n;
            }
        }
    }
    return 0;
}

static  size_t
local_ucs2_strdup(unsigned short **dst, unsigned short const *src)
{
    if (dst == 0) {
        return 0;
    }
    free(*dst);         /* free old string pointer */
    *dst = 0;
    if (src != 0) {
        size_t  n;
        for (n = 0; src[n] != 0; ++n) { /* calc src string length */
        }
        if (n > 0) {    /* string length without zero termination */
            assert(sizeof(*src) >= 2);
            assert(sizeof(*src) == sizeof(**dst));
            *dst = lame_calloc(unsigned short, n + 1);
            if (*dst != 0) {
                memcpy(*dst, src, n * sizeof(**dst));
                (*dst)[n] = 0;
                return n;
            }
        }
    }
    return 0;
}


static  size_t
local_ucs2_strlen(unsigned short const *s)
{
    size_t  n = 0;
    if (s != 0) {
        while (*s++) {
            ++n;
        }
    }
    return n;
}


static size_t
local_ucs2_substr(unsigned short** dst, unsigned short const* src, size_t start, size_t end)
{
    size_t const len = 1 + 1 + ((start < end) ? (end - start) : 0);
    size_t n = 0;
    unsigned short *ptr = lame_calloc(unsigned short, len);
    *dst = ptr;
    if (ptr == 0 || src == 0) {
        return 0;
    }
    if (hasUcs2ByteOrderMarker(src[0])) {
        ptr[n++] = src[0];
        if (start == 0) {
            ++start;
        }
    }
    while (start < end) {
        ptr[n++] = src[start++];
    }
    ptr[n] = 0;
    return n;
}

static int
local_ucs2_pos(unsigned short const* str, unsigned short c)
{
    int     i;
    for (i = 0; str != 0 && str[i] != 0; ++i) {
        if (str[i] == c) {
            return i;
        }
    }
    return -1;
}

static int
local_char_pos(char const* str, char c)
{
    int     i;
    for (i = 0; str != 0 && str[i] != 0; ++i) {
        if (str[i] == c) {
            return i;
        }
    }
    return -1;
}

static int
maybeLatin1(unsigned short const* text)
{
    if (text) {
        unsigned short bom = *text++;
        while (*text) {
            unsigned short c = toLittleEndian(bom, *text++);
            if (c > 0x00fe) return 0;
        }
    }
    return 1;
}

static int searchGenre(char const* genre);
static int sloppySearchGenre(char const* genre);

static int
lookupGenre(char const* genre)
{
    char   *str;
    int     num = strtol(genre, &str, 10);
    /* is the input a string or a valid number? */
    if (*str) {
        num = searchGenre(genre);
        if (num == GENRE_NAME_COUNT) {
            num = sloppySearchGenre(genre);
        }
        if (num == GENRE_NAME_COUNT) {
            return -2; /* no common genre text found */
        }
    }
    else {
        if ((num < 0) || (num >= GENRE_NAME_COUNT)) {
            return -1; /* number unknown */
        }
    }
    return num;
}

static unsigned char *
writeLoBytes(unsigned char *frame, unsigned short const *str, size_t n);

static char*
local_strdup_utf16_to_latin1(unsigned short const* utf16)
{
    size_t  len = local_ucs2_strlen(utf16);
    unsigned char* latin1 = lame_calloc(unsigned char, len+1);
    writeLoBytes(latin1, utf16, len);
    return (char*)latin1;
}


static int
id3tag_set_genre_utf16(lame_t gfp, unsigned short const* text)
{
    lame_internal_flags* gfc = gfp->internal_flags;
    int   ret;
    if (text == 0) {
        return -3;
    }
    if (!hasUcs2ByteOrderMarker(text[0])) {
        return -3;
    }
    if (maybeLatin1(text)) {
        char*   latin1 = local_strdup_utf16_to_latin1(text);
        int     num = lookupGenre(latin1);
        free(latin1);
        if (num == -1) return -1; /* number out of range */
        if (num >= 0) {           /* common genre found  */
            gfc->tag_spec.flags |= CHANGED_FLAG;
            gfc->tag_spec.genre_id3v1 = num;
            copyV1ToV2(gfp, ID_GENRE, genre_names[num]);
            return 0;
        }
    }
    ret = id3v2_add_ucs2_lng(gfp, ID_GENRE, 0, text);
    if (ret == 0) {
        gfc->tag_spec.flags |= CHANGED_FLAG;
        gfc->tag_spec.genre_id3v1 = GENRE_INDEX_OTHER;
    }
    return ret;
}

/*
Some existing options for ID3 tag can be specified by --tv option
as follows.
--tt <value>, --tv TIT2=value
--ta <value>, --tv TPE1=value
--tl <value>, --tv TALB=value
--ty <value>, --tv TYER=value
--tn <value>, --tv TRCK=value
--tg <value>, --tv TCON=value
(although some are not exactly same)*/

int
id3tag_set_albumart(lame_t gfp, const char *image, size_t size)
{
    int     mimetype = MIMETYPE_NONE;
    lame_internal_flags *gfc = 0;

    if (is_lame_internal_flags_null(gfp)) {
        return 0;
    }
    gfc = gfp->internal_flags;

    if (image != 0) {
        unsigned char const *data = (unsigned char const *) image;
        /* determine MIME type from the actual image data */
        if (2 < size && data[0] == 0xFF && data[1] == 0xD8) {
            mimetype = MIMETYPE_JPEG;
        }
        else if (4 < size && data[0] == 0x89 && strncmp((const char *) &data[1], "PNG", 3) == 0) {
            mimetype = MIMETYPE_PNG;
        }
        else if (4 < size && strncmp((const char *) data, "GIF8", 4) == 0) {
            mimetype = MIMETYPE_GIF;
        }
        else {
            return -1;
        }
    }
    if (gfc->tag_spec.albumart != 0) {
        free(gfc->tag_spec.albumart);
        gfc->tag_spec.albumart = 0;
        gfc->tag_spec.albumart_size = 0;
        gfc->tag_spec.albumart_mimetype = MIMETYPE_NONE;
    }
    if (size < 1 || mimetype == MIMETYPE_NONE) {
        return 0;
    }
    gfc->tag_spec.albumart = lame_calloc(unsigned char, size);
    if (gfc->tag_spec.albumart != 0) {
        memcpy(gfc->tag_spec.albumart, image, size);
        gfc->tag_spec.albumart_size = (unsigned int)size;
        gfc->tag_spec.albumart_mimetype = mimetype;
        gfc->tag_spec.flags |= CHANGED_FLAG;
        id3tag_add_v2(gfp);
    }
    return 0;
}

static unsigned char *
set_4_byte_value(unsigned char *bytes, uint32_t value)
{
    int     i;
    for (i = 3; i >= 0; --i) {
        bytes[i] = value & 0xffUL;
        value >>= 8;
    }
    return bytes + 4;
}

static uint32_t
toID3v2TagId(char const *s)
{
    unsigned int i, x = 0;
    if (s == 0) {
        return 0;
    }
    for (i = 0; i < 4 && s[i] != 0; ++i) {
        char const c = s[i];
        unsigned int const u = 0x0ff & c;
        x <<= 8;
        x |= u;
        if (c < 'A' || 'Z' < c) {
            if (c < '0' || '9' < c) {
                return 0;
            }
        }
    }
    return x;
}

static uint32_t
toID3v2TagId_ucs2(unsigned short const *s)
{
    unsigned int i, x = 0;
    unsigned short bom = 0;
    if (s == 0) {
        return 0;
    }
    bom = s[0];
    if (hasUcs2ByteOrderMarker(bom)) {
        ++s;
    }
    for (i = 0; i < 4 && s[i] != 0; ++i) {
        unsigned short const c = toLittleEndian(bom, s[i]);
        if (c < 'A' || 'Z' < c) {
            if (c < '0' || '9' < c) {
                return 0;
            }
        }
        x <<= 8;
        x |= c;
    }
    return x;
}

#if 0
static int
isNumericString(uint32_t frame_id)
{
    switch (frame_id) {
    case ID_DATE:
    case ID_TIME:
    case ID_TPOS:
    case ID_TRACK:
    case ID_YEAR:
        return 1;
    }
    return 0;
}
#endif

static int
isMultiFrame(uint32_t frame_id)
{
    switch (frame_id) {
    case ID_TXXX:
    case ID_WXXX:
    case ID_COMMENT:
    case ID_SYLT:
    case ID_APIC:
    case ID_GEOB:
    case ID_PCNT:
    case ID_AENC:
    case ID_LINK:
    case ID_ENCR:
    case ID_GRID:
    case ID_PRIV:
        return 1;
    }
    return 0;
}

#if 0
static int
isFullTextString(int frame_id)
{
    switch (frame_id) {
    case ID_VSLT:
    case ID_COMMENT:
        return 1;
    }
    return 0;
}
#endif

static FrameDataNode *
findNode(id3tag_spec const *tag, uint32_t frame_id, FrameDataNode const *last)
{
    FrameDataNode *node = last ? last->nxt : tag->v2_head;
    while (node != 0) {
        if (node->fid == frame_id) {
            return node;
        }
        node = node->nxt;
    }
    return 0;
}

static void
appendNode(id3tag_spec * tag, FrameDataNode * node)
{
    if (tag->v2_tail == 0 || tag->v2_head == 0) {
        tag->v2_head = node;
        tag->v2_tail = node;
    }
    else {
        tag->v2_tail->nxt = node;
        tag->v2_tail = node;
    }
}

static void
setLang(char *dst, char const *src)
{
    int     i;
    if (src == 0 || src[0] == 0) {
        dst[0] = 'e';
        dst[1] = 'n';
        dst[2] = 'g';
    }
    else {
        for (i = 0; i < 3 && src && *src; ++i) {
            dst[i] = src[i];
        }
        for (; i < 3; ++i) {
            dst[i] = ' ';
        }
    }
}

static int
isSameLang(char const *l1, char const *l2)
{
    char    d[3];
    int     i;
    setLang(d, l2);
    for (i = 0; i < 3; ++i) {
        char    a = tolower(l1[i]);
        char    b = tolower(d[i]);
        if (a < ' ')
            a = ' ';
        if (b < ' ')
            b = ' ';
        if (a != b) {
            return 0;
        }
    }
    return 1;
}

static int
isSameDescriptor(FrameDataNode const *node, char const *dsc)
{
    size_t  i;
    if (node->dsc.enc == 1 && node->dsc.dim > 0) {
        return 0;
    }
    for (i = 0; i < node->dsc.dim; ++i) {
        if (!dsc || node->dsc.ptr.l[i] != dsc[i]) {
            return 0;
        }
    }
    return 1;
}

static int
isSameDescriptorUcs2(FrameDataNode const *node, unsigned short const *dsc)
{
    size_t  i;
    if (node->dsc.enc != 1 && node->dsc.dim > 0) {
        return 0;
    }
    for (i = 0; i < node->dsc.dim; ++i) {
    ￿ox￿���￾��ƭy�B�ʈ[Z]HYX\��Y���]�]�[�H�\��ۈHY��Y�
�[H�NNNJH�[HHNNNNB�Y�
�[JH٘��Y��X˞YX\�H�[N٘��Y��X˙�Y�H�S��ѓQ��B��U�UՌ�ٜQ�PT�YX\�NB�B�����Y�Y����Y[�
[YW�ٜ����\�
��[Y[�
B�[YW��\��[ٛY�
�٘�HٜOH�ٜO�[�\��[ٛY��Y�
٘����[Y[�	��
��[Y[�
H�[��\
	�٘��Y��X˘�[Y[��[Y[�
N٘��Y��X˙�Y�H�S��ѓQ��Z[�̗�����Y�H٘��Y��X˙�Y�Y݌���][�W���ٜQ��QS����[Y[�
N٘��Y��X˙�Y�H�Y�B�B�B��[��Y�Y����X�[YW�ٜ����\�
��X�B��\����
��X��[�[YW��\��[ٛY�
�٘�HٜOH�ٜO�[�\��[ٛY��[��]H�Y�
٘����X�	��
��X�H[��[HH]��X�Nʈ�X��܈�[YQ݌H�X��[X�\��[��
�Y�
�[HH�[H��MJH�[HH�]HLN�ʈ�X��[X�\��وQ݌H�[��YۛܙY�܈Q݌H
�٘��Y��X˙�Y�H
�S��ѓQ�QՌ�ѓQ�B�Y�
�[JH٘��Y��X˝�X��݌HH�[N٘��Y��X˙�Y�H�S��ѓQ��B�ʈ���܈H�[�X��[�Y�\�H�ȋ�YH�\��X�[ۜ���X��[�H�����X�	��Y�
�X��[�	��
��X��[�
H٘��Y��X˙�Y�H
�S��ѓQ�QՌ�ѓQ�B��U�UՌ�ٜQ��P��X�NB��]\���]B��ʈ�[\��X[��������]]\ۉ�ܝX�H
��]X�[���[�����
����\�
������\�
�̊B�[��ۙY�\��[��ۙY�\�̎��H��\�
��N̈H��\�
�̊NY�
X�H��XZ��B�
��
�̎H�[H
�OH̊N�]\���H̎B����]X������\���^\\�[J����\���\�
B��\����܊�H�\�
�
N��OH��H�\�
��
JHY�
	��H����H	։�Y�
�OH
H�]\��B�B�B��]\��B����]X�[����P�\\�Y
����\������\��JB��\���H�^\\�[J
NHH�^\\�[JK
N�H�\�
�
N�H�\�
�JN�[H
�OH�HY�
�OH
H�]\��NB�Y�
�HOH	ˉ��ʈ�YHX���]�][ۈ
��[H

�H	��
�J�OH	��B�B�H�^\\�[J�NHH�^\\�[JK�N�H�\�
�
N�H�\�
�JNB��]\��B����]X�[����T�\�����J����\�
����JB�[�N�܈
HH�H���WӐSQW�����JHY�
��P�\\�Y
���K���Wۘ[Y\�WJJH�]\��NB�B��]\�����WӐSQW���B����]X�[���\�����J����\�����JB�[�N�܈
HH�H���WӐSQW�����JHY�
[�[�����
���K���Wۘ[Y\�WJJH�]\��NB�B��]\�����WӐSQW���B���[��Y�Y���[��J[YW�ٜ����\�
����JB�[YW��\��[ٛY�
�٘�HٜOH�ٜO�[�\��[ٛY��[��]HY�
٘������H	��
����JH[�����[HH�����J���JNY�
�[HOHLJH�]\���[N٘��Y��X˙�Y�H�S��ѓQ��Y�
�[H�H
H٘��Y��X˙���W�݌HH�[N���HH���Wۘ[Y\��[WNB�[�٘��Y��X˙���W�݌HH���W��V�T�٘��Y��X˙�Y�HQՌ�ѓQ��B��U�UՌ�ٜQ�S��K���JNB��]\���]B����]X���W����Sٓ��J��[YQ]S��H���
���JB���W��HY�
��JH�HL�ʈXY\���H
��
�N�ʈ^[��[���Y���]�
��KO��[��Y�][������Y�
��KO���[H�
H�
���KO���[H
�NB��
���KO��[N��XZ����N��Y�
��KO���[H�
H�
�
��KO���[J�H
��B��
���KO��[H
����XZ��B�B��]\���B���]X���W����Sِ�[Y[���J��[YQ]S��H���
���JB���W��HY�
��JH�HL�ʈXY\���H
��
�N�ʈ^[��[���Y���
��ʈ[��Y�
��]�
��KO���[��Y�][�������
�H
���KO���[N��XZ����N���
��
���KO���[H
����XZ��B��]�
��KO��[��Y�][�������
���KO��[N��XZ����N���
���KO��[H
����XZ��B�B��]\���B���]X���W����Sٕ���J��[YQ]S��H���
���JB���W��HY�
��JH�HL�ʈXY\���H
�Y�
��KO���[H�
H�
�N�ʈ^[��[���Y���]�
��KO���[��Y�][�������
�H
���KO���[N��XZ����N���
��
���KO���[H
����XZ��B�B�Y�
��KO��[H�
H�]�
��KO��[��Y�][�������
���KO��[N��XZ����N���
���KO��[HHN�ʈP��O�][�K�\��
���XZ��B�B�B��]\���B���]X�[��ۙY�\�
��ܚ]P�\��[��ۙY�\�
���[YK�\����
�����W��B��[H
�KJH
���[YJ�H
����B��]\����[YNB���]X�[��ۙY�\�
��ܚ]UX���[��ۙY�\�
���[YK[��ۙY�ܝ���
�����W��B�Y�
��
H[��ۙY�ܝ�����H
����[H
�KJH[��ۙY�ܝ����H�]Q[�X[���
����N
���[YJ�H��H	���
���[YJ�H��H	�
���
NB�B��]\����[YNB���]X�[��ۙY�\�
��ܚ]SО]\�[��ۙY�\�
���[YK[��ۙY�ܝ���
�����W��B�Y�
��
H[��ۙY�ܝ�����H
���Y�
\����]Sܙ\�X\�����JH�����KN�ʈ�\��
�B��[H
�KJH[��ۙY�ܝ����H�]Q[�X[���
����NY�
��H��H�
���[YJ�H��ʈ�[���B�[�
���[YJ�H��B�B�B��]\����[YNB���]X�[��ۙY�\�
���ٜ�[YW��Y[�
[��ۙY�\�
���[YK��[YQ]S��H���
���JB���W�����H��Sِ�[Y[���J��JNY�
��L
H��[YHH��؞]Wݘ[YJ��[YK��KO��Y
N��[YHH��؞]Wݘ[YJ��[YK
Z[�̗�H
�HL
JNʈ�X\��X�]HXY\��Y�
�
���[YJ�H
���[YJ�Hʈ[��[��\��\܈�]H
�
���[YJ�H��KO��[��OHH�H�ʈ��]\�[��Y�
�
���[YJ�H��KO���N
���[YJ�H��KO���WN
���[YJ�H��KO����Nʈ\��\܈��\���]J��\�]܈
�Y�
��KO���[��OHJH��[YHHܚ]P�\����[YK��KO�������KO���[JN
���[YJ�HB�[���[YHHܚ]UX�����[YK��KO�����K��KO���[JN
���[YJ�H
���[YJ�HB�ʈ�[Y[��[^
�Y�
��KO��[��OHJH��[YHHܚ]P�\����[YK��KO������KO��[JNB�[���[YHHܚ]UX�����[YK��KO����K��KO��[JNB�B��]\����[YNB���]X�[��ۙY�\�
���ٜ�[YW�\���[��ۙY�\�
���[YK��[YQ]S��H���
���JB���W�����H��Sٓ��J��JNY�
��L
H��[YHH��؞]Wݘ[YJ��[YK��KO��Y
N��[YHH��؞]Wݘ[YJ��[YK
[��ۙYۙ�
�HL
JNʈ�X\��X�]HXY\��Y�
�
���[YJ�H
���[YJ�Hʈ�X\�H[��[��\��\܈�]H�[�X�HT�NNKLH�ܛX]
�
���[YJ�H��KO��[��OHH�H�Y�
��KO���[H�
HY�
��KO���[��OHJH��[YHHܚ]P�\����[YK��KO�������KO���[JN
���[YJ�HB�[���[YHHܚ]UX�����[YK��KO�����K��KO���[JN
���[YJ�H
���[YJ�HB�B�Y�
��KO��[��OHJH��[YHHܚ]P�\����[YK��KO������KO��[JNB�[���[YHHܚ]UX�����[YK��KO����K��KO��[JNB�B��]\����[YNB���]X�[��ۙY�\�
���ٜ�[YW�
[��ۙY�\�
���[YK��[YQ]S��H���
���JB���W�����H��Sٕ���J��JNY�
��L
H��[YHH��؞]Wݘ[YJ��[YK��KO��Y
N��[YHH��؞]Wݘ[YJ��[YK
[��ۙYۙ�
�HL
JNʈ�X\��X�]HXY\��Y�
�
���[YJ�H
���[YJ�HY�
��KO���[H�
Hʈ�X\�H[��[��\��\܈�]H�[�X�HT�NNKLH�ܛX]
�
���[YJ�H��KO���[��OHH�H�Y�
��KO���[��OHJH��[YHHܚ]P�\����[YK��KO�������KO���[JN
���[YJ�HB�[���[YHHܚ]UX�����[YK��KO�����K��KO���[JN
���[YJ�H
���[YJ�HB�B�Y�
��KO��[��OHJH��[YHHܚ]P�\����[YK��KO������KO��[JNB�[���[YHHܚ]SО]\���[YK��KO����K��KO��[JNB�B��]\����[YNB���]X�[��ۙY�\�
���ٜ�[YW�X�[��ۙY�\�
���[YK����\�
�Z[Y]\K���[��ۙY�\�
�]K��W���JB�ʈQ݌����[�\�TP���[YN��
�XY\��܈	�X�YX�\�I�Q��TPȏ��
�^[��[��	�
�RSQH\H^��[�ψ	�
�X�\�H\H	�
�\��\[ۈ^��[��X�ܙ[���[��[�ψ	

B�
�X�\�H]H�[�\�H]O��
�Y�
Z[Y]\H	��]H	����JH��[YHH��؞]Wݘ[YJ��[YK��SQW�
	��	��	��	��N��[YHH��؞]Wݘ[YJ��[YK
[��ۙYۙ�

���[�Z[Y]\JH
���JJNʈ�X\��X�]HXY\��Y�
�
���[YJ�H
���[YJ�Hʈ�X\�H[��[��\��\܈�]H�[�X�HT�NNKLH�ܛX]
�
���[YJ�Hʈ�HZ[YW�\H
��[H

�Z[Y]\JH
���[YJ�H
�Z[Y]\J�B�
���[YJ�Hʈ�X�\�H\H�
�
���[YJ�Hʈ[\H\��\[ۈ�Y[
�
���[YJ�Hʈ�HH[XY�]H
��[H
��KKJH
���[YJ�H
�]J�B�B��]\����[YNB��[��Y�Y��ٚY[�[YJ[YW�ٜ����\�
��Y[�[YJB�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B�Y�
�Y[�[YH	��
��Y[�[YJHY�
��[��Y[�[YJHH�Y[�[YV�HOH	���]\��LNB��]\��Y�Y���^[���][�Jٜ�Y[�[YK	��Y[�[YV�JNB��]\��B��[��Y�Y��ٚY[�[YW��M�[YW�ٜ���[��ۙY�ܝ
��Y[�[YJB�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B�Y�
�Y[�[YH	��
��Y[�[YJH��W�H\����]Sܙ\�X\����Y[�[YV�JN[��ۙY�ܝ����\�]܈H���][�P�\��Y[�[YK	���\��Y�HH�NZ[�̗������[YW�H�݌�Y�����Y[�[YJNY�
�[�����[��Y[�[YJH
J�
H�Y[�[YV��HOH�\�]܊H�]\��LNB��Y�HH
��[YW����
H	����Y�HH
��[YW���M�H	����Y̗HH
��[YW���
H	����Y�HH��[YW�	���Y�
��[YW�OH
H[��ۙY�ܝ
�H[�����[����X���	��Y[�[YK
��[�����[��Y[�[YJJN��HY�Y���^[���]�M�ٜ�Y
N��YJ
N�]\�����B�B��]\��LNB��^\��[��Y�Y��ٚY[�[YW���[YW�ٜ���[��ۙY�ܝ
��Y[�[YJN�[��Y�Y��ٚY[�[YW���[YW�ٜ���[��ۙY�ܝ
��Y[�[YJB�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B��]\��Y�Y��ٚY[�[YW��M�ٜ�Y[�[YJNB����W��[YW�]�݌��Y�[YW�ٜ[��ۙY�\�
��Y��\���W���JB�[YW��\��[ٛY�
�٘�H�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B�٘�HٜO�[�\��[ٛY�Y�
\��Y��X��Y�٘��W��WѓQ�H�]\��B����X�Y�Y��X��Y�٘��[YW�]�݌��YȊN��Y��[�\���H\��Y��X��Y�٘�QՌ�ѓQ�����WѓQ�ʈ��]H[��و����Y[��X�X^H���][��\�[ۈHY����W�]W�[��H٘��Y��X˝]H���[�٘��Y��X˝]JH���W�\�\��[��H٘��Y��X˘\�\����[�٘��Y��X˘\�\�H���W�[�[W�[��H٘��Y��X˘[�[H���[�٘��Y��X˘[�[JH���W��[Y[��[��H٘��Y��X˘�[Y[����[�٘��Y��X˘�[Y[�
H�ʈܚ]HY�Y�^X�H�\]Y\�Y܈Y��Y[�ݙ\���
�Y�

]W�[����B�
\�\��[����B�
[�[W�[����B�
�[Y[��[����B�
٘��Y��X˝�X��݌H	��
�[Y[��[����
JJH\���HNB�Y�
\���H��W�Y���N[��ۙY�\�
���W�Y�\�Y�Y���N����\�
�[�[X\��[YHH�S�]X�����\�
�Z[YWڜY�H�[XY�ڜYȎ�]X�����\�
�Z[YW���H�[XY���Ȏ�]X�����\�
�Z[YW�Y�H�[XY��Y���Y�
ٜO��[W�[\\�OHPV���ӕSJHY݌�Y]Y[�\�][ۊٜٜO��[W�[\\�B��ʈ�[]H��HوY��\�[���LX�]HY�XY\�
�Y���HHLY�
٘��Y��X˘[�[X\�	��٘��Y��X˘[�[X\��^�JH�]�
٘��Y��X˘[�[X\��[Y]\JH��RSQUTWҔQ΂�[�[X\��[YHHZ[YWڜY����XZ����RSQUTW��΂�[�[X\��[YHHZ[YW������XZ����RSQUTW�Q���[�[X\��[YHHZ[YW�Y���XZ��B�Y�
[�[X\��[YJHY���H
�L
�
���[�[�[X\��[YJH
�٘��Y��X˘[�[X\��^�NB�B�Y�Y��X��Y�H	�٘��Y��X��Y�
Y�����XYOH
H��[YQ]S��H
���N�܈
��HHY�����XY���HOH���HH��KO��
HY�
��KO��YOHQ��QS���KO��YOHQ���HY���H
���Sِ�[Y[���J��JNB�[�Y�
\ќ�[YRYX]�[����KO��Y��SQW�
	��
JJHY���H
���Sٕ���J��JNB�[�Y���H
���Sٓ��J��JNB�B�B�B�Y�
\��Y��X��Y�٘�QՌ�ѓQ�HʈY�YH�]\�وY[���Y���H
�٘��Y��X˜Y[����NB�Y�
��HY���JH�]\��Y���NB�Y�
�Y��\�OH
H�]\��B�H�Y��\�ʈ�Y�XY\��\�[����[HY[�Y�Y\�
�
�
�H	���
�
�H	���
�
�H	���ʈ��\��ۈ�[X�\���
�
�
�H��
�
�Hʈ�X\��Y��]H
�
�
�Hʈ��]H[��Y���HH�[��HHXY\���H
�Y�\�Y�Y���HHY���HHLʈ[��HY�\�Y��H[������]\��\�H[��ۚY�X���
��]\��X\�[�XX��]K�܈�X�]�[
�
�
�H
[��ۙY�\�H

Y�\�Y�Y���H���JH	�ٝJN
�
�H
[��ۙY�\�H

Y�\�Y�Y���H��M
H	�ٝJN
�
�H
[��ۙY�\�H

Y�\�Y�Y���H���	�ٝJN
�
�H
[��ۙY�\�H
Y�\�Y�Y���H	�ٝJN�ʂ�
���N�H�[XZ[�\�وHY���[Y\�[�Y[��Y�[�JB�
�\�H���[�����ۚ^�Y���]�[��[�TQ�]Y[�XY\�
����\X\�[��[�H�]��X[K��O��[�^Y\�
�[�][]Y\�ۛ����\HQ��\��ۈ�Y��H���
�]�[�Y�^Hۉ��XY]���[��[�]	�X�X[B�
��\�H[�Z�H]��H�[����Ȉ]\���[����
�[��\�H�\H^��[Y\�YY\�K��
��ʈ�XX���[YH[�Y��Y�Y��X��Y�H	�٘��Y��X��Y�
Y�����XYOH
H��[YQ]S��H
���N�܈
��HHY�����XY���HOH���HH��KO��
HY�
��KO��YOHQ��QS���KO��YOHQ���HH�ٜ�[YW��Y[�
��JNB�[�Y�
\ќ�[YRYX]�[����KO��Y��SQW�
	��
JJHH�ٜ�[YW�
��JNB�[�H�ٜ�[YW�\�����JNB�B�B�B�Y�
[�[X\��[YJHH�ٜ�[YW�X�[�[X\��[YK٘��Y��X˘[�[X\��٘��Y��X˘[�[X\��^�JNB�ʈ�X\�[�HY[���]\��Y[\�
Y���HH
H�Y��\�JN�]\��Y���NB�B��]\��B��[��Y�Y�ܚ]W݌�[YW�ٜ
B�[YW��\��[ٛY�
�٘�H�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B�٘�HٜO�[�\��[ٛY����X�Y�Y��X��Y�٘��ܚ]H���N��Y��Y�
\��Y��X��Y�٘��W��WѓQ�H�]\��B�Y�
\��Y��X��Y�٘��S��ѓQ�H[��ۙY�\�
�Y�H��W�Y���K���H[YW�]�݌��Y�ٜ
NY�H[YW�[�[��ۙY�\��NY�
Y�OH
H�]\��LNB�Y���HH[YW�]�݌��Y�ٜY��NY�
Y���H��H��YJY��]\��LNB�[���W�Nʈܚ]HY�\�X�H[���]��X[H]���[��][ۈ
��܈
HH�HY���N��JHY�[[^W؞]J٘�Y�WKJNB�B���YJY��]\��
[�
HY���N�ʈ�Y�����^�Y�Ј
�B��]\��B���]X�[��ۙY�\�
����^ٚY[
[��ۙY�\�
��Y[����\�
�^��W���K[�Y
B��[H
��KKJHY�
^	��
�^
H
��Y[
�H
�^
�B�[�
��Y[
�HYB�B��]\���Y[B����W��[YW�]�݌W�Y�[YW�ٜ[��ۙY�\�
��Y��\���W���JB���W����Y���HHL�[YW��\��[ٛY�
�٘���Y�
ٜOH
H�]\��B�Y�
��HY���JH�]\��Y���NB�٘�HٜO�[�\��[ٛY�Y�
٘�OH
H�]\��B�Y�
�Y��\�OH
H�]\��B�Y�
\��Y��X��Y�٘�����WѓQ�H�]\��B�Y�
\��Y��X��Y�٘��S��ѓQ�H[��ۙY�\�
�H�Y��\�[�YH\��Y��X��Y�٘��P�ՌWѓQ������\�YX\��N�ʈ�Y�Y[�Y�Y\�
�
�
�H	���
�
�H	���
�
�H	���ʈ�XX��Y[[�Y��H��^ٚY[
٘��Y��X˝]K�Y
NH��^ٚY[
٘��Y��X˘\�\��Y
NH��^ٚY[
٘��Y��X˘[�[K�Y
N��[��YX\��Y�٘��Y��X˞YX\�NH��^ٚY[
٘��Y��X˞YX\��YX\���SY
Nʈ[Z]�[Y[��Y[���]\�Y�H�X�\��X��YY
�H��^ٚY[
٘��Y��X˘�[Y[�٘��Y��X˝�X��݌H����Y
NY�
٘��Y��X˝�X��݌JHʈ�X\�H�^�]H�[�X�HH�\��ۈK�HY��
�
�H
�
�H٘��Y��X˝�X��݌NB�
�
�H٘��Y��X˙���W�݌N�]\��Y���NB��]\��B��[��Y�Y�ܚ]W݌J[YW�ٜ
B�[YW��\��[ٛY��٘�H��W�K�N[��ۙY�\�Y�L�N�Y�
\�[YW��\��[ٛY�۝[
ٜ
JH�]\��B�٘�HٜO�[�\��[ٛY��HH��[يY��H[YW�]�݌W�Y�ٜY�JNY�
��JH�]\��B�ʈܚ]HY�\�X�H[���]��X[H]���[��][ۈ
��܈
HH�H���JHY�[[^W؞]J٘�Y�WKJNB��]\��
[�
H��ʈ�Y�\��^Y��HوL��]\���[��Ј
�B￿