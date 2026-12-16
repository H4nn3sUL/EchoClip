/* -*- mode: C; mode: fold -*- */
/*
 * set/get functions for lame_global_flags
 *
 * Copyright (c) 2001-2005 Alexander Leidinger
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

/* $Id: set_get.c,v 1.104 2017/09/06 15:07:30 robert Exp $ */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include "lame.h"
#include "machine.h"
#include "encoder.h"
#include "util.h"
#include "bitstream.h"  /* because of compute_flushbits */

#include "set_get.h"
#include "lame_global_flags.h"

/*
 * input stream description
 */


/* number of samples */
/* it's unlikely for this function to return an error */
int
lame_set_num_samples(lame_global_flags * gfp, unsigned long num_samples)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 2^32-1 */
        gfp->num_samples = num_samples;
        return 0;
    }
    return -1;
}

unsigned long
lame_get_num_samples(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->num_samples;
    }
    return 0;
}


/* input samplerate */
int
lame_set_in_samplerate(lame_global_flags * gfp, int in_samplerate)
{
    if (is_lame_global_flags_valid(gfp)) {
        if (in_samplerate < 1)
            return -1;
        /* input sample rate in Hz,  default = 44100 Hz */
        gfp->samplerate_in = in_samplerate;
        return 0;
    }
    return -1;
}

int
lame_get_in_samplerate(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->samplerate_in;
    }
    return 0;
}


/* number of channels in input stream */
int
lame_set_num_channels(lame_global_flags * gfp, int num_channels)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 2 */
        if (2 < num_channels || 0 >= num_channels) {
            return -1;  /* we don't support more than 2 channels */
        }
        gfp->num_channels = num_channels;
        return 0;
    }
    return -1;
}

int
lame_get_num_channels(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->num_channels;
    }
    return 0;
}


/* scale the input by this amount before encoding (not used for decoding) */
int
lame_set_scale(lame_global_flags * gfp, float scale)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 1 */
        gfp->scale = scale;
        return 0;
    }
    return -1;
}

float
lame_get_scale(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->scale;
    }
    return 0;
}


/* scale the channel 0 (left) input by this amount before 
   encoding (not used for decoding) */
int
lame_set_scale_left(lame_global_flags * gfp, float scale)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 1 */
        gfp->scale_left = scale;
        return 0;
    }
    return -1;
}

float
lame_get_scale_left(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->scale_left;
    }
    return 0;
}


/* scale the channel 1 (right) input by this amount before 
   encoding (not used for decoding) */
int
lame_set_scale_right(lame_global_flags * gfp, float scale)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 1 */
        gfp->scale_right = scale;
        return 0;
    }
    return -1;
}

float
lame_get_scale_right(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->scale_right;
    }
    return 0;
}


/* output sample rate in Hz */
int
lame_set_out_samplerate(lame_global_flags * gfp, int out_samplerate)
{
    if (is_lame_global_flags_valid(gfp)) {
        /*
         * default = 0: LAME picks best value based on the amount
         *              of compression
         * MPEG only allows:
         *  MPEG1    32, 44.1,   48khz
         *  MPEG2    16, 22.05,  24
         *  MPEG2.5   8, 11.025, 12
         *
         * (not used by decoding routines)
         */
        if (out_samplerate != 0) {
            int     v=0;
            if (SmpFrqIndex(out_samplerate, &v) < 0)
                return -1;
        }
        gfp->samplerate_out = out_samplerate;
        return 0;
    }
    return -1;
}

int
lame_get_out_samplerate(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->samplerate_out;
    }
    return 0;
}




/*
 * general control parameters
 */

/* collect data for an MP3 frame analzyer */
int
lame_set_analysis(lame_global_flags * gfp, int analysis)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > analysis || 1 < analysis)
            return -1;
        gfp->analysis = analysis;
        return 0;
    }
    return -1;
}

int
lame_get_analysis(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->analysis && 1 >= gfp->analysis);
        return gfp->analysis;
    }
    return 0;
}


/* write a Xing VBR header frame */
int
lame_set_bWriteVbrTag(lame_global_flags * gfp, int bWriteVbrTag)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 1 (on) for VBR/ABR modes, 0 (off) for CBR mode */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > bWriteVbrTag || 1 < bWriteVbrTag)
            return -1;
        gfp->write_lame_tag = bWriteVbrTag;
        return 0;
    }
    return -1;
}

int
lame_get_bWriteVbrTag(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->write_lame_tag && 1 >= gfp->write_lame_tag);
        return gfp->write_lame_tag;
    }
    return 0;
}



/* decode only, use lame/mpglib to convert mp3 to wav */
int
lame_set_decode_only(lame_global_flags * gfp, int decode_only)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > decode_only || 1 < decode_only)
            return -1;
        gfp->decode_only = decode_only;
        return 0;
    }
    return -1;
}

int
lame_get_decode_only(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->decode_only && 1 >= gfp->decode_only);
        return gfp->decode_only;
    }
    return 0;
}


#if DEPRECATED_OR_OBSOLETE_CODE_REMOVED
/* 1=encode a Vorbis .ogg file.  default=0 */
/* DEPRECATED */
int CDECL lame_set_ogg(lame_global_flags *, int);
int CDECL lame_get_ogg(const lame_global_flags *);
#else
#endif

/* encode a Vorbis .ogg file */
/* DEPRECATED */
int
lame_set_ogg(lame_global_flags * gfp, int ogg)
{
    (void) gfp;
    (void) ogg;
    return -1;
}

int
lame_get_ogg(const lame_global_flags * gfp)
{
    (void) gfp;
    return 0;
}


/*
 * Internal algorithm selection.
 * True quality is determined by the bitrate but this variable will effect
 * quality by selecting expensive or cheap algorithms.
 * quality=0..9.  0=best (very slow).  9=worst.  
 * recommended:  3     near-best quality, not too slow
 *               5     good quality, fast
 *               7     ok quality, really fast
 */
int
lame_set_quality(lame_global_flags * gfp, int quality)
{
    if (is_lame_global_flags_valid(gfp)) {
        if (quality < 0) {
            gfp->quality = 0;
        }
        else if (quality > 9) {
            gfp->quality = 9;
        }
        else {
            gfp->quality = quality;
        }
        return 0;
    }
    return -1;
}

int
lame_get_quality(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->quality;
    }
    return 0;
}


/* mode = STEREO, JOINT_STEREO, DUAL_CHANNEL (not supported), MONO */
int
lame_set_mode(lame_global_flags * gfp, MPEG_mode mode)
{
    if (is_lame_global_flags_valid(gfp)) {
        int     mpg_mode = mode;
        /* default: lame chooses based on compression ratio and input channels */
        if (mpg_mode < 0 || MAX_INDICATOR <= mpg_mode)
            return -1;  /* Unknown MPEG mode! */
        gfp->mode = mode;
        return 0;
    }
    return -1;
}

MPEG_mode
lame_get_mode(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(gfp->mode < MAX_INDICATOR);
        return gfp->mode;
    }
    return NOT_SET;
}


#if DEPRECATED_OR_OBSOLETE_CODE_REMOVED
/*
  mode_automs.  Use a M/S mode with a switching threshold based on
  compression ratio
  DEPRECATED
*/
int CDECL lame_set_mode_automs(lame_global_flags *, int);
int CDECL lame_get_mode_automs(const lame_global_flags *);
#else
#endif

/* Us a M/S mode with a switching threshold based on compression ratio */
/* DEPRECATED */
int
lame_set_mode_automs(lame_global_flags * gfp, int mode_automs)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > mode_automs || 1 < mode_automs)
            return -1;
        lame_set_mode(gfp, JOINT_STEREO);
        return 0;
    }
    return -1;
}

int
lame_get_mode_automs(const lame_global_flags * gfp)
{
    (void) gfp;
    return 1;
}


/*
 * Force M/S for all frames.  For testing only.
 * Requires mode = 1.
 */
int
lame_set_force_ms(lame_global_flags * gfp, int force_ms)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > force_ms || 1 < force_ms)
            return -1;
        gfp->force_ms = force_ms;
        return 0;
    }
    return -1;
}

int
lame_get_force_ms(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->force_ms && 1 >= gfp->force_ms);
        return gfp->force_ms;
    }
    return 0;
}


/* Use free_format. */
int
lame_set_free_format(lame_global_flags * gfp, int free_format)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > free_format || 1 < free_format)
            return -1;
        gfp->free_format = free_format;
        return 0;
    }
    return -1;
}

int
lame_get_free_format(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->free_format && 1 >= gfp->free_format);
        return gfp->free_format;
    }
    return 0;
}



/* Perform ReplayGain analysis */
int
lame_set_findReplayGain(lame_global_flags * gfp, int findReplayGain)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > findReplayGain || 1 < findReplayGain)
            return -1;
        gfp->findReplayGain = findReplayGain;
        return 0;
    }
    return -1;
}

int
lame_get_findReplayGain(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->findReplayGain && 1 >= gfp->findReplayGain);
        return gfp->findReplayGain;
    }
    return 0;
}


/* Decode on the fly. Find the peak sample. If ReplayGain analysis is 
   enabled then perform it on the decoded data. */
int
lame_set_decode_on_the_fly(lame_global_flags * gfp, int decode_on_the_fly)
{
    if (is_lame_global_flags_valid(gfp)) {
#ifndef DECODE_ON_THE_FLY
        return -1;
#else
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > decode_on_the_fly || 1 < decode_on_the_fly)
            return -1;

        gfp->decode_on_the_fly = decode_on_the_fly;

        return 0;
#endif
    }
    return -1;
}

int
lame_get_decode_on_the_fly(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->decode_on_the_fly && 1 >= gfp->decode_on_the_fly);
        return gfp->decode_on_the_fly;
    }
    return 0;
}

#if DEPRECATED_OR_OBSOLETE_CODE_REMOVED
/* DEPRECATED: now does the same as lame_set_findReplayGain()
   default = 0 (disabled) */
int CDECL lame_set_ReplayGain_input(lame_global_flags *, int);
int CDECL lame_get_ReplayGain_input(const lame_global_flags *);

/* DEPRECATED: now does the same as
   lame_set_decode_on_the_fly() && lame_set_findReplayGain()
   default = 0 (disabled) */
int CDECL lame_set_ReplayGain_decode(lame_global_flags *, int);
int CDECL lame_get_ReplayGain_decode(const lame_global_flags *);

/* DEPRECATED: now does the same as lame_set_decode_on_the_fly()
   default = 0 (disabled) */
int CDECL lame_set_findPeakSample(lame_global_flags *, int);
int CDECL lame_get_findPeakSample(const lame_global_flags *);
#else
#endif

/* DEPRECATED. same as lame_set_decode_on_the_fly() */
int
lame_set_findPeakSample(lame_global_flags * gfp, int arg)
{
    return lame_set_decode_on_the_fly(gfp, arg);
}

int
lame_get_findPeakSample(const lame_global_flags * gfp)
{
    return lame_get_decode_on_the_fly(gfp);
}

/* DEPRECATED. same as lame_set_findReplayGain() */
int
lame_set_ReplayGain_input(lame_global_flags * gfp, int arg)
{
    return lame_set_findReplayGain(gfp, arg);
}

int
lame_get_ReplayGain_input(const lame_global_flags * gfp)
{
    return lame_get_findReplayGain(gfp);
}

/* DEPRECATED. same as lame_set_decode_on_the_fly() &&
   lame_set_findReplayGain() */
int
lame_set_ReplayGain_decode(lame_global_flags * gfp, int arg)
{
    if (lame_set_decode_on_the_fly(gfp, arg) < 0 || lame_set_findReplayGain(gfp, arg) < 0)
        return -1;
    else
        return 0;
}

int
lame_get_ReplayGain_decode(const lame_global_flags * gfp)
{
    if (lame_get_decode_on_the_fly(gfp) > 0 && lame_get_findReplayGain(gfp) > 0)
        return 1;
    else
        return 0;
}


/* set and get some gapless encoding flags */

int
lame_set_nogap_total(lame_global_flags * gfp, int the_nogap_total)
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->nogap_total = the_nogap_total;
        return 0;
    }
    return -1;
}

int
lame_get_nogap_total(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->nogap_total;
    }
    return 0;
}

int
lame_set_nogap_currentindex(lame_global_flags * gfp, int the_nogap_index)
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->nogap_current = the_nogap_index;
        return 0;
    }
    return -1;
}

int
lame_get_nogap_currentindex(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->nogap_current;
    }
    return 0;
}


/* message handlers */
int
lame_set_errorf(lame_global_flags * gfp, void (*func) (const char *, va_list))
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->report.errorf = func;
        return 0;
    }
    return -1;
}

int
lame_set_debugf(lame_global_flags * gfp, void (*func) (const char *, va_list))
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->report.debugf = func;
        return 0;
    }
    return -1;
}

int
lame_set_msgf(lame_global_flags * gfp, void (*func) (const char *, va_list))
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->report.msgf = func;
        return 0;
    }
    return -1;
}


/*
 * Set one of
 *  - brate
 *  - compression ratio.
 *
 * Default is compression ratio of 11.
 */
int
lame_set_brate(lame_global_flags * gfp, int brate)
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->brate = brate;
        if (brate > 320) {
            gfp->disable_reservoir = 1;
        }
        return 0;
    }
    return -1;
}

int
lame_get_brate(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->brate;
    }
    return 0;
}

int
lame_set_compression_ratio(lame_global_flags * gfp, float compression_ratio)
{
    if (is_lame_global_flags_valid(gfp)) {
        gfp->compression_ratio = compression_ratio;
        return 0;
    }
    return -1;
}

float
lame_get_compression_ratio(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->compression_ratio;
    }
    return 0;
}




/*
 * frame parameters
 */

/* Mark as copyright protected. */
int
lame_set_copyright(lame_global_flags * gfp, int copyright)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > copyright || 1 < copyright)
            return -1;
        gfp->copyright = copyright;
        return 0;
    }
    return -1;
}

int
lame_get_copyright(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->copyright && 1 >= gfp->copyright);
        return gfp->copyright;
    }
    return 0;
}


/* Mark as original. */
int
lame_set_original(lame_global_flags * gfp, int original)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 1 (enabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > original || 1 < original)
            return -1;
        gfp->original = original;
        return 0;
    }
    return -1;
}

int
lame_get_original(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->original && 1 >= gfp->original);
        return gfp->original;
    }
    return 0;
}


/*
 * error_protection.
 * Use 2 bytes from each frame for CRC checksum.
 */
int
lame_set_error_protection(lame_global_flags * gfp, int error_protection)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */

        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > error_protection || 1 < error_protection)
            return -1;
        gfp->error_protection = error_protection;
        return 0;
    }
    return -1;
}

int
lame_get_error_protection(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->error_protection && 1 >= gfp->error_protection);
        return gfp->error_protection;
    }
    return 0;
}


#if DEPRECATED_OR_OBSOLETE_CODE_REMOVED
/* padding_type. 0=pad no frames  1=pad all frames 2=adjust padding(default) */
int CDECL lame_set_padding_type(lame_global_flags *, Padding_type);
Padding_type CDECL lame_get_padding_type(const lame_global_flags *);
#else
#endif

/*
 * padding_type.
 *  PAD_NO     = pad no frames
 *  PAD_ALL    = pad all frames
 *  PAD_ADJUST = adjust padding
 */
int
lame_set_padding_type(lame_global_flags * gfp, Padding_type padding_type)
{
    (void) gfp;
    (void) padding_type;
    return 0;
}

Padding_type
lame_get_padding_type(const lame_global_flags * gfp)
{
    (void) gfp;
    return PAD_ADJUST;
}


/* MP3 'private extension' bit. Meaningless. */
int
lame_set_extension(lame_global_flags * gfp, int extension)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */
        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (0 > extension || 1 < extension)
            return -1;
        gfp->extension = extension;
        return 0;
    }
    return -1;
}

int
lame_get_extension(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        assert(0 <= gfp->extension && 1 >= gfp->extension);
        return gfp->extension;
    }
    return 0;
}


/* Enforce strict ISO compliance. */
int
lame_set_strict_ISO(lame_global_flags * gfp, int val)
{
    if (is_lame_global_flags_valid(gfp)) {
        /* default = 0 (disabled) */
        /* enforce disable/enable meaning, if we need more than two values
           we need to switch to an enum to have an apropriate representation
           of the possible meanings of the value */
        if (val < MDB_DEFAULT || MDB_MAXIMUM < val)
            return -1;
        gfp->strict_ISO = val;
        return 0;
    }
    return -1;
}

int
lame_get_strict_ISO(const lame_global_flags * gfp)
{
    if (is_lame_global_flags_valid(gfp)) {
        return gfp->strict_ISO;
    }
    return 0;
}




/********************************************************************
 * quantization/noise shaping 
 ***********************************************************************/

/* Disable the bit reservoir. For testing only. */
int
lame_set_disable_reservoir(lame_global_flags * gfp, int disable_reservoir)
{
    if (is_l�9￾�z{���q�^￿�2v��6���6����B6��R ��V�W72����rv�B��&RF�p��𠠢�F�W7B�6���f�W2���@����WE�6���F�W7B�����&�f�w2�vg�f�BF�W7B�����b��5����&�f�w5�ƖB�vg����vg��6���F�W7B�F�W7C��&WGW&���Т&WGW&����Р�f�@����WE�6���F�W7B�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg��6���F�W7C��Т&WGW&���Р�������WE�6���F�W7E���B�����&�f�w2�vg�f�BF�W7B�����b��5����&�f�w5�ƖB�vg����vg��6���F�W7E���B�F�W7C��&WGW&���Т&WGW&����Р�f�@����WE�6���F�W7E���B�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg��6���F�W7E���C��Т&WGW&���Р���ǒW6RD�f��6������@����WE�D��ǒ�����&�f�w2�vg���D��ǒ�����b��5����&�f�w5�ƖB�vg����vg�D��ǒ�D��Ǔ��&WGW&���Т&WGW&����Р�������WE�D��ǒ�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�D��Ǔ��Т&WGW&���Р����ǒW6RD�f�6��B&�6�2���@����WE�D�6��B�����&�f�w2�vg���D�6��B�����b��5����&�f�w5�ƖB�vg����vg�D�6��B�D�6��C��&WGW&���Т&WGW&����Р�������WE�D�6��B�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�D�6��C��Т&WGW&���Р���F�6&�D����@����WE��D������&�f�w2�vg����D������b��5����&�f�w5�ƖB�vg����vg��D���D���&WGW&���Т&WGW&����Р�������WE��D��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg��D���Т&WGW&���Р���6V�7BD�f������@����WE�D�G�R�����&�f�w2�vg���D�G�R�����b��5����&�f�w5�ƖB�vg���������D�G�R6���&R6�fW'FVBF��V����vg�D�G�R�D�G�S��&WGW&���Т&WGW&����Р�������WE�D�G�R�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�D�G�S��Т&WGW&���Р���6V�7BD�f���B6�R���@����WE�D�7W'fR�����&�f�w2�vg�f�BD�7W'fR�����b��5����&�f�w5�ƖB�vg����vg�D�7W'fR�D�7W'fS��&WGW&���Т&WGW&����Р�f�@����WE�D�7W'fR�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�D�7W'fS��Т&WGW&���Р����vW"D�'�F��2��F"���@����WE�D��vW"�����&�f�w2�vg�f�BD��vW"�����b��5����&�f�w5�ƖB�vg����vg�D���W%�"�D��vW#��&WGW&���Т&WGW&����Р�f�@����WE�D��vW"�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�D���W%�#��Т&WGW&���Р���6V�7BD�FF�fRF�W7F��66�V����@����WE�F���R�����&�f�w2�vg���F���R�����b��5����&�f�w5�ƖB�vg����vg�F���R�F���S��&WGW&���Т&WGW&����Р�������WE�F���R�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�F���S��Т&WGW&���Р��6�bDU$T4DTE�%�%4�UDU��U�T�dT@���4DT4����WE�F���F&����&�f�w2�vg���F���F&����4DT4����WE�F���F&��7B����&�f�w2�vg���6V�P�6V��`���6V�7BF�R�VF�72&�F��W6VB'�F�RD�FF�fRWF��fVƖ����@����WE�F���F&����&�f�w2�vg���F���F&����f��vg���f��F���F&�&WGW&���Р�������WE�F���F&��7B����&�f�w2�vg�����f��vg����6�WFR�F�RG�R��v�V�W"��W""�2F�R�ǒ7W'f�f���&WGW&�#��Р���F�W7B���D"�F�R�B&V�rv��6�FF�fRD��fV�F�W7F���7W'2���@����WE�F��V��F�f�G������&�f�w2�vg�f�BF��V��F�f�G������b��5����&�f�w5�ƖB�vg����vg�F��V��F�f�G��F��V��F�f�G���&WGW&���Т&WGW&����Р�f�@����WE�F��V��F�f�G��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�F��V��F�f�G���Т&WGW&���Р���&VF�7F&�ƗG�Ɩ֗B��4�F�ƗG�f������B���WE�vƖ֗B�����&�f�w2�vg���7vƖ֗B��������WE�vƖ֗B�6�7B����&�f�w2�vg����������WE�vƖ֗B�����&�f�w2�vg���7vƖ֗B�����f��vg���f��7vƖ֗C��&WGW&���Р�������WE�vƖ֗B�6�7B����&�f�w2�vg�����f��vg��&WGW&���Р�������&�6�G�W2F�F�ffW"&WGvVV�6��V���FVfV����f��7FW&V��&�6�G�W26��@��f�7FW&V��&�6�G�W2��F�ffW ���@����WE�����fe���B�����&�f�w2�vg�������fe���B�����b��5����&�f�w5�ƖB�vg����vg�6��E��6�2�����fe���B�6��E��6����VB�6��E��6����C��&WGW&���Т&WGW&����Р�������WE�����fe���B�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�����b�vg�6��E��6�2�6��E��6����VB��&WGW&���6��B&�6�2��VBF�F�ffW"��V�P�&WGW&����B6WB�F�7V�VB�f�6VB�6��B��Т&WGW&���Р���W6RFV����6���VffV7B��@����WE�6UFV������&�f�w2�vg���W6UFV������b��5����&�f�w5�ƖB�vg�����FVfV���V�&�B����V��6RF�6&���&���r��bvR�VB�&RF��Gv�f�W0�vR�VBF�7v�F6�F��V��F��fR�&�&�FR&W&W6V�F����F�R�6�&���w2�F�Rf�R���b��W6UFV���bbW6UFV�������vg�W6UFV����W6UFV��ð�&WGW&���ТТ&WGW&����Р�������WE�6UFV��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����76W'B��vg�W6UFV���bb�vg�W6UFV����&WGW&�vg�W6UFV��ð�Т&WGW&���Р���W6R��W"���V��6���VffV7B��@����WE�FW$6�&F�����&�f�w2�vg�f�B&F�򐧰��b��5����&�f�w5�ƖB�vg�����FVfV�������W"���V��6������b��&F��bb&F�������vg���W$6�&F���&F��&WGW&���ТТ&WGW&����Р�f�@����WE�FW$6�&F���7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����76W'B���vg���W$6�&F��bbvg���W$6�&F������U�vg���W$6�&F�������&WGW&�vg���W$6�&F��Т&WGW&���Р���W6R6WVF�7V'7FW6����F����@����WE�V'7FW�����&�f�w2�vg����F�������b��5����&�f�w5�ƖB�vg�����FVfV�����7V'7FW��6R6�������b���F��bb�F���r���vg�7V'7FW������F����&WGW&���ТТ&WGW&����Р�������WE�V'7FW�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����76W'B��vg�7V'7FW����bbvg�7V'7FW�����r���&WGW&�vg�7V'7FW������Т&WGW&���Р��66�f7F�266���@����WE�g66������&�f�w2�vg���f����b��5����&�f�w5�ƖB�vg����vg���6U������f����"���&WGW&���Т&WGW&����Р�������WE�g66��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&��vg���6U�����"�����Т&WGW&���Р��7V&&�6�v����@����WE�V&&�6�������&�f�w2�vg���6&v�␧���b��5����&�f�w5�ƖB�vg����vg�7V&&�6�����6&v�㰢&WGW&���Т&WGW&����Р�������WE�V&&�6�����7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�7V&&�6���㰢Т&WGW&���Р���F�6&�6��B&�6�2���@����WE��6��E��6�2�����&�f�w2�vg�������E��6�2�����b��5����&�f�w5�ƖB�vg�����V��6RF�6&���&���r��bvR�VB�&RF��Gv�f�W0�vR�VBF�7v�F6�F��V��F��fR�&�&�FR&W&W6V�F����F�R�6�&���w2�F�Rf�R���b������E��6�2bb����E��6�2����vg�6��E��6�2�����E��6�2�6��E��6���7V�VB�6��E��6����VC��&WGW&���ТТ&WGW&����Р�������WE��6��E��6�2�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����7v�F6��vg�6��E��6�2���FVfV���66R6��E��6����WC��&WGW&����66R6��E��6���7V�VC��&WGW&���66R6��E��6����VC��66R6��E��6����C��66R6��E��6���6VC��&WGW&���ТТ&WGW&����Р���f�6R6��B&�6�2���@����WE��6U���E��6�2�����&�f�w2�vg���6��E��6�2�����b��5����&�f�w5�ƖB�vg�����V��6RF�6&���&���r��bvR�VB�&RF��Gv�f�W0�vR�VBF�7v�F6�F��V��F��fR�&�&�FR&W&W6V�F����F�R�6�&���w2�F�Rf�R���b��6��E��6�2��6��E��6�2��&WGW&������b�6��E��6�2���vg�6��E��6�2�6��E��6���6VC��V�R�b�vg�6��E��6�2�6��E��6���6VB��vg�6��E��6�2�6��E��6����VC���&WGW&���Т&WGW&����Р�������WE��6U���E��6�2�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����7v�F6��vg�6��E��6�2���FVfV���66R6��E��6����WC��&WGW&����66R6��E��6���7V�VC��66R6��E��6����VC��66R6��E��6����C��&WGW&���66R6��E��6���6VC��&WGW&���ТТ&WGW&����Р�������WE���E��&W6��E�&҆����&�f�w2�vg�f�B�Ґ����b��5����&�f�w5�ƖB�vg����vg�GF6�F�&R��Ӱ�&WGW&���Т&WGW&����Р�f�@����WE���E��&W6��E�&҆6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�GF6�F�&S��Т&WGW&���Р�������WE���E��&W6��E������&�f�w2�vg�f�B2�����b��5����&�f�w5�ƖB�vg����vg�GF6�F�&U��3��&WGW&���Т&WGW&����Р�f�@����WE���E��&W6��E��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�GF6�F�&U���Т&WGW&���Р�������WE���E��&W6��B�����&�f�w2�vg�f�B��f�B2�����b��5����&�f�w5�ƖB�vg�������WE���E��&W6��E�&҆vg��ғ�����WE���E��&W6��E��vg�2���&WGW&���Т&WGW&����Р������WB4��2V��6VB4Т��f���F�Rg&��R�F�R&&VǒV��6VB4G2������B�25E$�tŒ�B&V6���VBF�W6RF��2�&V6W6R7�6��F�2�@��F�R�B���66�����7B'WB�B�7B��FV6�W'0���v�&RF�W6R&�G0���@����WE���6�2�����&�f�w2�vg���V��6�2�����b��5����&�f�w5�ƖB�vg���������V��6�26���&R6�fW'FVBF��V�����b��V��6�2bbV��6�2�B���vg�V��6�2�V��6�3��&WGW&���ТТ&WGW&����Р�������WE���6�2�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����76W'B��vg�V��6�2bbvg�V��6�2�B���&WGW&�vg�V��6�3��Т&WGW&���Р����򢢢����������������������������������������������������������������W&��f&�&�2�6��&R6WB�����&��FVB&V6W6RF�W���&R�W6RF�6���Ɩ6F����������������������������������������������������������������������TrfW'6������Tr�����Tr����"��Tr��� ���@����WE�W'6���6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2�6fr�W'6����ТТ&WGW&���Р���V��W"FV�����@����WE���W%�V���6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2�������W%�V����ТТ&WGW&���Р��FF��FFVBF�F�RV��F�R��WB��@����WE���W%�FF���6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2�������W%�FF����ТТ&WGW&���Р���6��R��Trg&����@����WE�&�6��R�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��&WGW&�Ssb�6fr��FU�#��ТТ&WGW&���Р�����W"�g&�2V��VB6�f"���@����WE�&��҆6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2�����&��V�W#��ТТ&WGW&���Р�������WE�e���5��V��R�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2�7e���e���5��V��S��ТТ&WGW&���Р���4DT4�����WE���U�6'VffW"�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2������6��S��6�WFU��6�&�G2�vf2�g6��R���&WGW&�6��S��ТТ&WGW&���Р�������WE�F�����7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2���r�F���㰢ТТ&WGW&���Р�������WE�VF�����v���7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&���ТТ&WGW&���Р�f�@����WE�V�6���6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&��f�B�vf2���r�V�6����ТТ&WGW&���Р�������WE��Ɨv����R�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2���r��Ɨv����S��ТТ&WGW&���Р�f�@����WE��Ɨ66��6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�vf2���r��Ɨ66���ТТ&WGW&���Р������w2W7F��FR�F�RF����W"�g&�2F�&RV��VB���ǒfƖB�b6���&�&�6WB��6��2���@����WE���&�2�6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��V��v�B��6�7B6�6��5�W%�&��Ssb�6fr��FU�#��V��v�B��6�6��5��V��R�vg���6��3��V��v�B��V��FF�������g&�2�����b�6�6��5��V��R��V�V��&WGW&���V������W7F��FR&6VB�W6W"6WB��6��3����b�6fr�6��&FU��6fr�6��&FU�WB����&W6�Ɩ��W7F��FR�r6��5��V��R��F�&�&W6��E���5��V��R���g&�5������b�6fr�6��&FU�����&W6��E���5��V��R�6�6��5��V��S��&W6��E���5��V��R��6fr�6��&FU�WC��&W6��E���5��V��R�6fr�6��&FU���Т�b�&W6��E���5��V��R����&WGW&���V���VǒF��V�6�v�B��W7F��FR��g&�5��f���&W6��E���5��V��R�6�6��5�W%�&�����b�g&�5�����������&WGW&����W&f�r��V�WfV�V����W7F��FR��g&�2�g&�5���&W6��E���5��V��R�g&�2�6�6��5�W%�&���6�6��5��V��R�6V�&W6��E���5��V��R���ТV�R��g&�2�6�6��5��V��R�6�6��5�W%�&���6�6��5��V��R�g&�2�6�6��5�W%�&���Т6�6��5��V��R��SsgVð�V��FF���6�6��5�W%�&���6�6��5��V��RR6�6��5�W%�&�����b�V��FF���SsgV��V��FF����6�6��5�W%�&���Т6�6��5��V��R��V��FF����g&�2���6�6��5��V��R�6�6��5�W%�&�����6�V6�F�6VR�bvRV�W&W7F��FVBF��&�2����b�F��&�2�vg�g&��Ғ���F��&�2�vg�g&��Ӳ��&WGW&�g&�3��ТТ&WGW&���Р�����������WE�&W6WB�����&�f�w2�vg���&W6WB�����b��5����&�f�w5�ƖB�vg����vg�&W6WB�&W6WC��&WGW&�Ǖ�&W6WB�vg�&W6WB����Т&WGW&����Р���������WE�6��F�֗�F��2�����&�f�w2�vg����F�����FR�����b��5����&�f�w5�ƖB�vg�����FR���FR������7v�F6���F�Ғ��66R�����vg�6��F�֗�F��2�ׂ��FS��&WGW&��F�Ӱ�Т66R��D�s���vg�6��F�֗�F��2��6F�r��FS��&WGW&��F�Ӱ�Т66R54S���vg�6��F�֗�F��2�6R��FS��&WGW&��F�Ӱ�ТFVfV���&WGW&��F�Ӱ�ТТ&WGW&����Р��f�����WE�&�FU�7Fu�WF�F�2�����&�f�w2�vg���b�����b��5����&�f�w5�ƖB�vg����vg�w&�FU�7Fu�WF�F�2�c��ЧР��������WE�&�FU�7Fu�WF�F�2�����&�f�w26�7B�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg�w&�FU�7Fu�WF�F�3��Т&WGW&���Р��򠠥T��T��TB�W�W&����6WGF��2�F�W6R&�F��2&R�B&���V@��������6����BW6RF�V�F�W�&RW�W&��������6��R� ���𠠢���W7B�F�W"F�ǒ6����FWfV�W"7v�F6� ����4DT4����WE�V������&�f�w2��f�B����f�����WE�V������&�f�w2�vg�f�Bf����b��5����&�f�w5�ƖB�vg����vg�GV���U��fð�vg�GV����ЧР��7W7F��f���6��������WE�6f�������&�f�w2�vg�F�&��f�������b��5����&�f�w5�ƖB�vg�����FVfV����vg��f����f����ЧР�f�@����WE�6f���6�7B����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg����&WGW&�vg��f����Т&WGW&���Р�6�bDU$T4DTE�%�%4�UDU��U�T�dT@���4DT4����WE�&W6WE���G2�����&�f�w2�������6V�P�6V��`��������WE�&W6WE���G2�����&�f�w2�vg���&W6WE���G2�����f��vg���f��&W6WE���G3��&WGW&���Р��������WE�&W6WE��V������&�f�w2�vg���&W6WE��V������f��vg���f��&W6WE��V���&WGW&���Р�7FF�2���6��������WE���5���VffW%���R����FW&��f�w26�7B�vf2�6��U�'VffW%���R����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs����6�7B6�6��5�W%�&��Ssb�6fr��FU�#����g&�5�W%�VffW"����WE���5�W%�VffW"������'2�3#����b�6fr�6��&FU�WB�c���'2�cC��V�R�b�6fr�6��&FU�WB�3#���'2�c��V�P��'2�3#���b�6fr�g&VU���B���'2�6fr�fu��G&FS��V�R�b�6fr�f'"�f'%�fb����'2�6fr�fu��G&FS��Т����6�7BB�����6�7B'b���6fr�fW'6�����s#��'2�6fr�6��&FU�WB�B���g&�5�W%�VffW"�'VffW%���R�'c��Т��F�&�&F����F�&��6fr�6��&FU��6fr�6��&FU�WC����WE���5�W%�VffW"�6�6��5�W%�&��g&�5�W%�VffW"�&F��Т&WGW&���WE���5�W%�VffW#��Р�������WE�������W%�e���2����vg�6��U�'VffW%���R�����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&�6��������WE���5���VffW%���R�vf2�'VffW%���R���ТТ&WGW&����T�$�4U%$����