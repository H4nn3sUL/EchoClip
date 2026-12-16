/* -*- mode: C; mode: fold -*- */
/*
 *      LAME MP3 encoding engine
 *
 *      Copyright (c) 1999-2000 Mark Taylor
 *      Copyright (c) 2000-2005 Takehiro Tominaga
 *      Copyright (c) 2000-2017 Robert Hegemann
 *      Copyright (c) 2000-2005 Gabriel Bouvigne
 *      Copyright (c) 2000-2004 Alexander Leidinger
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

/* $Id: lame.c,v 1.377 2017/09/26 12:14:02 robert Exp $ */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif


#include "lame.h"
#include "machine.h"

#include "encoder.h"
#include "util.h"
#include "lame_global_flags.h"
#include "gain_analysis.h"
#include "bitstream.h"
#include "quantize_pvt.h"
#include "set_get.h"
#include "quantize.h"
#include "psymodel.h"
#include "version.h"
#include "VbrTag.h"
#include "tables.h"


#if defined(__FreeBSD__) && !defined(__alpha__)
#include <floatingpoint.h>
#endif
#ifdef __riscos__
#include "asmstuff.h"
#endif

#ifdef __sun__
/* woraround for SunOS 4.x, it has SEEK_* defined here */
#include <unistd.h>
#endif


#define LAME_DEFAULT_QUALITY 3



int
is_lame_global_flags_valid(const lame_global_flags * gfp)
{
    if (gfp == NULL)
        return 0;
    if (gfp->class_id != LAME_ID)
        return 0;
    return 1;
}


int
is_lame_internal_flags_valid(const lame_internal_flags * gfc)
{
    if (gfc == NULL)
        return 0;
    if (gfc->class_id != LAME_ID)
        return 0;
    if (gfc->lame_init_params_successful <=0)
        return 0;
    return 1;
}



static  FLOAT
filter_coef(FLOAT x)
{
    if (x > 1.0)
        return 0.0;
    if (x <= 0.0)
        return 1.0;

    return cos(PI / 2 * x);
}

static void
lame_init_params_ppflt(lame_internal_flags * gfc)
{
    SessionConfig_t *const cfg = &gfc->cfg;
    
    /***************************************************************/
    /* compute info needed for polyphase filter (filter type==0, default) */
    /***************************************************************/

    int     band, maxband, minband;
    FLOAT   freq;
    int     lowpass_band = 32;
    int     highpass_band = -1;

    if (cfg->lowpass1 > 0) {
        minband = 999;
        for (band = 0; band <= 31; band++) {
            freq = band / 31.0;
            /* this band and above will be zeroed: */
            if (freq >= cfg->lowpass2) {
                lowpass_band = Min(lowpass_band, band);
            }
            if (cfg->lowpass1 < freq && freq < cfg->lowpass2) {
                minband = Min(minband, band);
            }
        }

        /* compute the *actual* transition band implemented by
         * the polyphase filter */
        if (minband == 999) {
            cfg->lowpass1 = (lowpass_band - .75) / 31.0;
        }
        else {
            cfg->lowpass1 = (minband - .75) / 31.0;
        }
        cfg->lowpass2 = lowpass_band / 31.0;
    }

    /* make sure highpass filter is within 90% of what the effective
     * highpass frequency will be */
    if (cfg->highpass2 > 0) {
        if (cfg->highpass2 < .9 * (.75 / 31.0)) {
            cfg->highpass1 = 0;
            cfg->highpass2 = 0;
            MSGF(gfc, "Warning: highpass filter disabled.  " "highpass frequency too small\n");
        }
    }

    if (cfg->highpass2 > 0) {
        maxband = -1;
        for (band = 0; band <= 31; band++) {
            freq = band / 31.0;
            /* this band and below will be zereod */
            if (freq <= cfg->highpass1) {
                highpass_band = Max(highpass_band, band);
            }
            if (cfg->highpass1 < freq && freq < cfg->highpass2) {
                maxband = Max(maxband, band);
            }
        }
        /* compute the *actual* transition band implemented by
         * the polyphase filter */
        cfg->highpass1 = highpass_band / 31.0;
        if (maxband == -1) {
            cfg->highpass2 = (highpass_band + .75) / 31.0;
        }
        else {
            cfg->highpass2 = (maxband + .75) / 31.0;
        }
    }

    for (band = 0; band < 32; band++) {
        FLOAT fc1, fc2;
        freq = band / 31.0f;
        if (cfg->highpass2 > cfg->highpass1) {
            fc1 = filter_coef((cfg->highpass2 - freq) / (cfg->highpass2 - cfg->highpass1 + 1e-20));
        }
        else {
            fc1 = 1.0f;
        }
        if (cfg->lowpass2 > cfg->lowpass1) {
            fc2 = filter_coef((freq - cfg->lowpass1)  / (cfg->lowpass2 - cfg->lowpass1 + 1e-20));
        }
        else {
            fc2 = 1.0f;
        }
        gfc->sv_enc.amp_filter[band] = fc1 * fc2;
    }
}


static void
optimum_bandwidth(double *const lowerlimit, double *const upperlimit, const unsigned bitrate)
{
/*
 *  Input:
 *      bitrate     total bitrate in kbps
 *
 *   Output:
 *      lowerlimit: best lowpass frequency limit for input filter in Hz
 *      upperlimit: best highpass frequency limit for input filter in Hz
 */
    int     table_index;

    typedef struct {
        int     bitrate;     /* only indicative value */
        int     lowpass;
    } band_pass_t;

    const band_pass_t freq_map[] = {
        {8, 2000},
        {16, 3700},
        {24, 3900},
        {32, 5500},
        {40, 7000},
        {48, 7500},
        {56, 10000},
        {64, 11000},
        {80, 13500},
        {96, 15100},
        {112, 15600},
        {128, 17000},
        {160, 17500},
        {192, 18600},
        {224, 19400},
        {256, 19700},
        {320, 20500}
    };


    table_index = nearestBitrateFullIndex(bitrate);

    (void) freq_map[table_index].bitrate;
    *lowerlimit = freq_map[table_index].lowpass;


/*
 *  Now we try to choose a good high pass filtering frequency.
 *  This value is currently not used.
 *    For fu < 16 kHz:  sqrt(fu*fl) = 560 Hz
 *    For fu = 18 kHz:  no high pass filtering
 *  This gives:
 *
 *   2 kHz => 160 Hz
 *   3 kHz => 107 Hz
 *   4 kHz =>  80 Hz
 *   8 kHz =>  40 Hz
 *  16 kHz =>  20 Hz
 *  17 kHz =>  10 Hz
 *  18 kHz =>   0 Hz
 *
 *  These are ad hoc values and these can be optimized if a high pass is available.
 */
/*    if (f_low <= 16000)
        f_high = 16000. * 20. / f_low;
    else if (f_low <= 18000)
        f_high = 180. - 0.01 * f_low;
    else
        f_high = 0.;*/

    /*
     *  When we sometimes have a good highpass filter, we can add the highpass
     *  frequency to the lowpass frequency
     */

    /*if (upperlimit != NULL)
     *upperlimit = f_high;*/
    (void) upperlimit;
}


static int
optimum_samplefreq(int lowpassfreq, int input_samplefreq)
{
/*
 * Rules:
 *  - if possible, sfb21 should NOT be used
 *
 */
    int     suggested_samplefreq = 44100;

    if (input_samplefreq >= 48000)
        suggested_samplefreq = 48000;
    else if (input_samplefreq >= 44100)
        suggested_samplefreq = 44100;
    else if (input_samplefreq >= 32000)
        suggested_samplefreq = 32000;
    else if (input_samplefreq >= 24000)
        suggested_samplefreq = 24000;
    else if (input_samplefreq >= 22050)
        suggested_samplefreq = 22050;
    else if (input_samplefreq >= 16000)
        suggested_samplefreq = 16000;
    else if (input_samplefreq >= 12000)
        suggested_samplefreq = 12000;
    else if (input_samplefreq >= 11025)
        suggested_samplefreq = 11025;
    else if (input_samplefreq >= 8000)
        suggested_samplefreq = 8000;

    if (lowpassfreq == -1)
        return suggested_samplefreq;

    if (lowpassfreq <= 15960)
        suggested_samplefreq = 44100;
    if (lowpassfreq <= 15250)
        suggested_samplefreq = 32000;
    if (lowpassfreq <= 11220)
        suggested_samplefreq = 24000;
    if (lowpassfreq <= 9970)
        suggested_samplefreq = 22050;
    if (lowpassfreq <= 7230)
        suggested_samplefreq = 16000;
    if (lowpassfreq <= 5420)
        suggested_samplefreq = 12000;
    if (lowpassfreq <= 4510)
        suggested_samplefreq = 11025;
    if (lowpassfreq <= 3970)
        suggested_samplefreq = 8000;

    if (input_samplefreq < suggested_samplefreq) {
        /* choose a valid MPEG sample frequency above the input sample frequency
           to avoid SFB21/12 bitrate bloat
           rh 061115
         */
        if (input_samplefreq > 44100) {
            return 48000;
        }
        if (input_samplefreq > 32000) {
            return 44100;
        }
        if (input_samplefreq > 24000) {
            return 32000;
        }
        if (input_samplefreq > 22050) {
            return 24000;
        }
        if (input_samplefreq > 16000) {
            return 22050;
        }
        if (input_samplefreq > 12000) {
            return 16000;
        }
        if (input_samplefreq > 11025) {
            return 12000;
        }
        if (input_samplefreq > 8000) {
            return 11025;
        }
        return 8000;
    }
    return suggested_samplefreq;
}





/* set internal feature flags.  USER should not access these since
 * some combinations will produce strange results */
static void
lame_init_qval(lame_global_flags * gfp)
{
    lame_internal_flags *const gfc = gfp->internal_flags;
    SessionConfig_t *const cfg = &gfc->cfg;

    switch (gfp->quality) {
    default:
    case 9:            /* no psymodel, no noise shaping */
        cfg->noise_shaping = 0;
        cfg->noise_shaping_amp = 0;
        cfg->noise_shaping_stop = 0;
        cfg->use_best_huffman = 0;
        cfg->full_outer_loop = 0;
        break;

    case 8:
        gfp->quality = 7;
        /*lint --fallthrough */
    case 7:            /* use psymodel (for short block and m/s switching), but no noise shapping */
        cfg->noise_shaping = 0;
        cfg->noise_shaping_amp = 0;
        cfg->noise_shaping_stop = 0;
        cfg->use_best_huffman = 0;
        cfg->full_outer_loop = 0;
        if (cfg->vbr == vbr_mt || cfg->vbr == vbr_mtrh) {
            cfg->full_outer_loop  = -1;
        }
        break;

    case 6:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        cfg->noise_shaping_amp = 0;
        cfg->noise_shaping_stop = 0;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 0;
        cfg->full_outer_loop = 0;
        break;

    case 5:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        cfg->noise_shaping_amp = 0;
        cfg->noise_shaping_stop = 0;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 0;
        cfg->full_outer_loop = 0;
        break;

    case 4:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        cfg->noise_shaping_amp = 0;
        cfg->noise_shaping_stop = 0;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 1;
        cfg->full_outer_loop = 0;
        break;

    case 3:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        cfg->noise_shaping_amp = 1;
        cfg->noise_shaping_stop = 1;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 1;
        cfg->full_outer_loop = 0;
        break;

    case 2:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        if (gfc->sv_qnt.substep_shaping == 0)
            gfc->sv_qnt.substep_shaping = 2;
        cfg->noise_shaping_amp = 1;
        cfg->noise_shaping_stop = 1;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 1; /* inner loop */
        cfg->full_outer_loop = 0;
        break;

    case 1:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        if (gfc->sv_qnt.substep_shaping == 0)
            gfc->sv_qnt.substep_shaping = 2;
        cfg->noise_shaping_amp = 2;
        cfg->noise_shaping_stop = 1;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 1;
        cfg->full_outer_loop = 0;
        break;

    case 0:
        if (cfg->noise_shaping == 0)
            cfg->noise_shaping = 1;
        if (gfc->sv_qnt.substep_shaping == 0)
            gfc->sv_qnt.substep_shaping = 2;
        cfg->noise_shaping_amp = 2;
        cfg->noise_shaping_stop = 1;
        if (cfg->subblock_gain == -1)
            cfg->subblock_gain = 1;
        cfg->use_best_huffman = 1; /*type 2 disabled because of it slowness,
                                      in favor of full outer loop search */
        cfg->full_outer_loop = 1;
        break;
    }

}



static double
linear_int(double a, double b, double m)
{
    return a + m * (b - a);
}



/********************************************************************
 *   initialize internal params based on data in gf
 *   (globalflags struct filled in by calling program)
 *
 *  OUTLINE:
 *
 * We first have some complex code to determine bitrate,
 * output samplerate and mode.  It is complicated by the fact
 * that we allow the user to set some or all of these parameters,
 * and need to determine best possible values for the rest of them:
 *
 *  1. set some CPU related flags
 *  2. check if we are mono->mono, stereo->mono or stereo->stereo
 *  3.  compute bitrate and output samplerate:
 *          user may have set compression ratio
 *          user may have set a bitrate
 *          user may have set a output samplerate
 *  4. set some options which depend on output samplerate
 *  5. compute the actual compression ratio
 *  6. set mode based on compression ratio
 *
 *  The remaining code is much simpler - it just sets options
 *  based on the mode & compression ratio:
 *
 *   set allow_diff_short based on mode
 *   select lowpass filter based on compression ratio & mode
 *   set the bitrate index, and min/max bitrates for VBR modes
 *   disable VBR tag if it is not appropriate
 *   initialize the bitstream
 *   initialize scalefac_band data
 *   set sideinfo_len (based on channels, CRC, out_samplerate)
 *   write an id3v2 tag into the bitstream
 *   write VBR tag into the bitstream
 *   set mpeg1/2 flag
 *   estimate the number of frames (based on a lot of data)
 *
 *   now we set more flags:
 *   nspsytune:
 *      see code
 *   VBR modes
 *      see code
 *   CBR/ABR
 *      see code
 *
 *  Finally, we set the algorithm flags based on the gfp->quality value
 *  lame_init_qval(gfp);
 *
 ********************************************************************/
int
lame_init_params(lame_global_flags * gfp)
{

    int     i;
    int     j;
    lame_internal_flags *gfc;
    SessionConfig_t *cfg;

    if (!is_lame_global_flags_valid(gfp)) 
        return -1;

    gfc = gfp->internal_flags;
    if (gfc == 0) 
        return -1;

    if (is_lame_internal_flags_valid(gfc))
        return -1; /* already initialized */

    /* start updating lame internal flags */
    gfc->class_id = LAME_ID;
    gfc->lame_init_params_successful = 0; /* will be set to one, when we get through until the end */

    if (gfp->samplerate_in < 1)
        return -1; /* input sample rate makes no sense */
    if (gfp->num_channels < 1 || 2 < gfp->num_channels)
        return -1; /* number of input channels makes no sense */
    if (gfp->samplerate_out != 0) {
        int   v=0;
        if (SmpFrqIndex(gfp->samplerate_out, &v) < 0)
            return -1; /* output sample rate makes no sense */
    }

    cfg = &gfc->cfg;

    cfg->enforce_min_bitrate = gfp->VBR_hard_min;
    cfg->analysis = gfp->analysis;
    if (cfg->analysis)
        gfp->write_lame_tag = 0;

    /* some file options not allowed if output is: not specified or stdout */
    if (gfc->pinfo != NULL)
        gfp->write_lame_tag = 0; /* disable Xing VBR tag */

    /* report functions */
    gfc->report_msg = gfp->report.msgf;
    gfc->report_dbg = gfp->report.debugf;
    gfc->report_err = gfp->report.errorf;

    if (gfp->asm_optimizations.amd3dnow)
        gfc->CPU_features.AMD_3DNow = has_3DNow();
    else
        gfc->CPU_features.AMD_3DNow = 0;

    if (gfp->asm_optimizations.mmx)
        gfc->CPU_features.MMX = has_MMX();
    else
        gfc->CPU_features.MMX = 0;

    if (gfp->asm_optimizations.sse) {
        gfc->CPU_features.SSE = has_SSE();
        gfc->CPU_features.SSE2 = has_SSE2();
    }
    else {
        gfc->CPU_features.SSE = 0;
        gfc->CPU_features.SSE2 = 0;
    }


    cfg->vbr = gfp->VBR;
    cfg->error_protection = gfp->error_protection;
    cfg->copyright = gfp->copyright;
    cfg->original = gfp->original;
    cfg->extension = gfp->extension;
    cfg->emphasis = gfp->emphasis;

    cfg->channels_in = gfp->num_channels;
    if (cfg->channels_in == 1)
        gfp->mode = MONO;
    cfg->channels_out = (gfp->mode == MONO) ? 1 : 2;
    if (gfp->mode != JOINT_STEREO)
        gfp->force_ms = 0; /* forced mid/side stereo for j-stereo only */
    cfg->force_ms = gfp->force_ms;

    if (cfg->vbr == vbr_off && gfp->VBR_mean_bitrate_kbps != 128 && gfp->brate == 0)
        gfp->brate = gfp->VBR_mean_bitrate_kbps;

    switch (cfg->vbr) {
    case vbr_off:
    case vbr_mtrh:
    case vbr_mt:
        /* these modes can handle free format condition */
        break;
    default:
        gfp->free_format = 0; /* mode can't be mixed with free format */
        break;
    }

    cfg->free_format = gfp->free_format;

    if (cfg->vbr == vbr_off && gfp->brate == 0) {
        /* no bitrate or compression ratio specified, use 11.025 */
        if (EQ(gfp->compression_ratio, 0))
            gfp->compression_ratio = 11.025; /* rate to compress a CD down to exactly 128000 bps */
    }

    /* find bitrate if user specify a compression ratio */
    if (cfg->vbr == vbr_off && gfp->compression_ratio > 0) {

        if (gfp->samplerate_out == 0)
            gfp->samplerate_out = map2MP3Frequency((int) (0.97 * gfp->samplerate_in)); /* round up with a margin of 3% */

        /* choose a bitrate for the output samplerate which achieves
         * specified compression ratio
         */
        gfp->brate = gfp->samplerate_out * 16 * cfg->channels_out / (1.e3 * gfp->compression_ratio);

        /* we need the version for the bitrate table look up */
        cfg->samplerate_index = SmpFrqIndex(gfp->samplerate_out, &cfg->version);
        assert(cfg->samplerate_index >=0);

        if (!cfg->free_format) /* for non Free Format find the nearest allowed bitrate */
            gfp->brate = FindNearestBitrate(gfp->brate, cfg->version, gfp->samplerate_out);
    }
    if (gfp->samplerate_out) {
        if (gfp->samplerate_out < 16000) {
            gfp->VBR_mean_bitrate_kbps = Max(gfp->VBR_mean_bitrate_kbps, 8);
            gfp->VBR_mean_bitrate_kbps = Min(gfp->VBR_mean_bitrate_kbps, 64);
        }
        else if (gfp->samplerate_out < 32000) {
            gfp->VBR_mean_bitrate_kbps = Max(gfp->VBR_mean_bitrate_kbps, 8);
            gfp->VBR_mean_bitrate_kbps = Min(gfp->VBR_mean_bitrate_kbps, 160);
        }
        else {
            gfp->VBR_mean_bitrate_kbps = Max(gfp->VBR_mean_bitrate_kbps, 32);
            gfp->VBR_mean_bitrate_kbps = Min(gfp->VBR_mean_bitrate_kbps, 320);
        }
    }
    /* WORK IN PROGRESS */
    /* mapping VBR scale to internal VBR quality settings */
    if (gfp->samplerate_out == 0 && (cfg->vbr == vbr_mt || cfg->vbr == vbr_mtrh)) {
        float const qval = gfp->VBR_q + gfp->VBR_q_frac;
        struct q_map { int sr_a; float qa, qb, ta, tb; int lp; };
        struct q_map const m[9]
        = { {48000, 0.0,6.5,  0.0,6.5, 23700}
          , {44100, 0.0,6.5,  0.0,6.5, 21780}
          , {32000, 6.5,8.0,  5.2,6.5, 15800}
          , {24000, 8.0,8.5,  5.2,6.0, 11850}
          , {22050, 8.5,9.01, 5.2,6.5, 10892}
          , {16000, 9.01,9.4, 4.9,6.5,  7903}
          , {12000, 9.4,9.6,  4.5,6.0,  5928}
          , {11025, 9.6,9.9,  5.1,6.5,  5446}
          , { 8000, 9.9,10.,  4.9,6.5,  3952}
        };
        for (i = 2; i < 9; ++i) {
            if (gfp->samplerate_in == m[i].sr_a) {
                if (qval < m[i].qa) {
                    double d = qval / m[i].qa;
                    d = d * m[i].ta;
                    gfp->VBR_q = (int)d;
                    gfp->VBR_q_frac = d - gfp->VBR_q;
                }
            }
            if (gfp->samplerate_in >= m[i].sr_a) {
                if (m[i].qa <= qval && qval < m[i].qb) {
                    float const q_ = m[i].qb-m[i].qa;
                    float const t_ = m[i].tb-m[i].ta;
                    double d = m[i].ta + t_ * (qval-m[i].qa) / q_;
                    gfp->VBR_q = (int)d;
                    gfp->VBR_q_frac = d - gfp->VBR_q;
                    gfp->samplerate_out = m[i].sr_a;
                    if (gfp->lowpassfreq == 0) {
                        gfp->lowpassfreq = -1;
                    }
                    break;
                }
            }
        }
    }

    /****************************************************************/
    /* if a filter has not been enabled, see if we should add one: */
    /****************************************************************/
    if (gfp->lowpassfreq == 0) {
        double  lowpass = 16000;
        double  highpass;

        switch (cfg->vbr) {
        case vbr_off:{
                optimum_bandwidth(&lowpass, &highpass, gfp->brate);
                break;
            }
        case vbr_abr:{
                optimum_bandwidth(&lowpass, &highpass, gfp->VBR_mean_bitrate_kbps);
                break;
            }
        case vbr_rh:{
                int const x[11] = {
                    19500, 19000, 18600, 18000, 17500, 16000, 15600, 14900, 12500, 10000, 3950
                };
                if (0 <= gfp->VBR_q && gfp->VBR_q <= 9) {
                    double  a = x[gfp->VBR_q], b = x[gfp->VBR_q + 1], m = gfp->VBR_q_frac;
                    lowpass = linear_int(a, b, m);
                }
                else {
                    lowpass = 19500;
                }
                break;
           �n{￾�z{���q�^￿�W2��6'Vb��6'Ve���R�6�f�E��R�"�3#scr����Р����������U�VffW%�VU��&�����vg��6�7BF�&�6�ŵ�6�7BF�&�6�%��6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF����f�gV�66���&WGW&������U�VffW%�V��FR�vg�6��6�"����2��6'Vb��6'Ve���R�6�F�&���R��3#scr����Р����������U�VffW%�FW&�fVE�VU��&�����vg��6�7BF�&�6յ�6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF����f�gV�66���&WGW&������U�VffW%�V��FR�vg�6�6ҳ����2��6'Vb��6'Ve���R�6�F�&���R�"�3#scr����Р����������U�VffW%�B�����&�f�w2�vg��6�7B��6�ŵ�6�7B��6�%��6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF������Bf�gV�66���d�B6�7B�&�����������6��V������b�����&WGW&������U�VffW%�V��FR�vg�6��6�"����2��6'Vb��6'Ve���R�6�����R���&ғ��Р����������U�VffW%��s"�����&�f�w2�vg��6�7B��6�ŵ�6�7B��6�%��6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF�������rf�gV�66���d�B6�7B�&�����������6��V������b�����&WGW&������U�VffW%�V��FR�vg�6��6�"����2��6'Vb��6'Ve���R�6�����R���&ғ��Р����������U�VffW%��r�����&�f�w2�vg��6�7B��6�ŵ�6�7B��6�%��6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF���3#sc�f�gV�66���&WGW&������U�VffW%�V��FR�vg�6��6�"����2��6'Vb��6'Ve���R�6�����R������Р�����������U�VffW%�FW&�fVB�����&�f�w2�vg��6��B��6յ������2��V��v�B6�"��6'Vb����6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF��������Bf�gV�66���&WGW&������U�VffW%�V��FR�vg�6�6ҳ����2��6'Vb��6'Ve���R�6�6��E��R�"�����Р����������U�VffW%�FW&�fVE�B����vg��6�7B��6յ�6�7B�����2��V��v�B6�"��6'Vb�6�7B���6'Ve���R�������WB�277V�BF�&R�&�Ɨ�VBF���������f�gV�66���d�B6�7B�&�����������6��V������b�����&WGW&������U�VffW%�V��FR�vg�6�6������2��6'Vb��6'Ve���R�6�����R�"��&ғ��Р����򢢢���������������������������������������������������������������f�6��2'VffW"�Bv�F����'�FF6��7Bg&��26��FR�&W6WB&W6W'f�6��RF� �'WB�VW�4�6��2��5BFF����'��F��2�F���2W6VBF�'&V��&vRf�����6WfW&��2f��0�F�Bv�V�6�6FV�FVBF�WF�W"v��FV6�Rv�F��v0�&V6W6RvR6WBF�R&W6W'f���F�W�v����FV6�R6WW&FVǐ�v�F��W'&�2ࢢ���������������������������������������������������������������������@������U��6��������&�f�w2�vg�V��v�B6�"��6'VffW"����6'VffW%���R������&2�����b��5����&�f�w5�ƖB�vg�������FW&��f�w2�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����f�6���G7G&V҆vf2�����bW6W"7V6�fVB'VffW"6��R��F�B6�V6�6��R���b��6'VffW%���R����6'VffW%���R�������&2�6���VffW"�vf2��6'VffW"��6'VffW%���R����6fU���f�W2�vf2���ТТ&WGW&�&3��Р���6�VB'�����E�&����6���6�F��2gFW"f�6��� ��b��v�F�w&�FR�r�C7c"����d%"Fw2���F�R&�G7G&V���@�����E��G7G&V҆����&�f�w2�vg�����b��5����&�f�w5�ƖB�vg�������FW&��f�w2�6�7Bvf2�vg���W&��f�w3���b�vf2����vf2�����&��V�W"�����b�vg�w&�FU�7Fu�WF�F�2����f���C7Fu�&�FU�"�vg���Т����Ɨ�R��7F�&�FF�F����W6VB'�g&�FV�����WB�vf2������G&FU���V��U�B���6��V��vf2������G&FU���V��U�B������WB�vf2������G&FU��6�G�U�B���6��V��vf2������G&FU��6�G�U�B�����vf2���r�V�6��������w&�FR����d%"�VFW"F�&�G7G&V����d%"FF���b�vf2�6fr�&�FU���r���f����f'%Fr�vg�����&WGW&���ТТ&WGW&����Р��򢢢����������������������������������������������������������������f�6���W&��4�6��'VffW'2�F�V��2'VffW'2���F�V�w&�FR�C2cFw2���&�G7G&V��������������������������������������������������������������������𠦖�������U��6������&�f�w2�vg�V��v�B6�"��6'VffW"����6'VffW%���R�������FW&��f�w2�vf3��6W76��6�f�u�6�7B�6fs��V�7FFUf%��W7c��6��B��'VffW%�%ճS%Ӱ�����2���66����6'VffW%���U�V���s����vR��2FB�DDT�����FF��F���R7W&Rw&��v�F�&V���FF6�&R6��G�FV6�VB�&V6W6R�SR�W&�v�F���Bw&������V��FF������g&�5�VgC����6��5��V��S����6�6��5�W%�&�������VVFVC�����5�W6�Ɩ��V6W76'���F�&�&W6���F�������b��5����&�f�w5�ƖB�vg����&WGW&����Тvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&����Т6fr�fvf2�6fs��W7b�fvf2�7e���� ��v2f�6��VG�6�VC����b�W7b�����5��V��R����&WGW&���Т6�6��5�W%�&��Ssb�6fr��FU�#����VVFVB�6��VFVB�6fr����6��5��V��R�W7b�����5��V��R��DDT�������WB�'VffW"��6��V��'VffW"�����66�������5�W6�Ɩ��V6W76'���5&W6�Ɩ��6W76'��6fr����b��5�W6�Ɩ��V6W76'����&W6���F����F�&��6fr�6��&FU���F�&��6fr�6��&FU�WC���FV��GVRF�&W6�Ɩ���VG2F�&Rf��VB��b&W6�Ɩ�6�RvWG26��VB��6��5��V��R��b��&W6���F��ТV��FF���6�6��5�W%�&���6��5��V��RR6�6��5�W%�&�����b�V��FF���Ssb��V��FF����6�6��5�W%�&���vf2�������W%�FF���V��FF���� �g&�5�VgB��6��5��V��R�V��FF����6�6��5�W%�&���v����g&�5�VgB�bb��2������6�7Bg&��V��vf2�����&��V�W#����'V�����VVFVB�W7b�����S���'V����&W6���F���b�'V���S"�'V���S#���b�'V����'V�������6'VffW%���U�V���r��6'VffW%���R��66�������bW6W"7V6�fVB'VffW"6��R��F�B6�V6�6��R���b��6'VffW%���R����6'VffW%���U�V���r�����6V���g&��FF��V������W&��6��'VffW'0��&Rf�6�V@�����2������U�VffW"�vg�'VffW%��'VffW%��'V�����6'VffW"��6'VffW%���U�V���r�����6'VffW"����3���66������3����WfV�6���6�6��6�&�V6R6WfW&�g&�2��f�W��������WBf��&W6��BF������Vs"������6�7B�u�&�2�vf2�����&��V�W"�g&��VӰ��b��u�&�2���g&�5�VgB��u�&�3��ТТ�6WBW7b�����5��V��RF��6�vR��FWFV7@���'&V���26����B�&RF���6R��&����W7b�����5��V��R�����b���2�����6�RG�R�fF�W'&���&WGW&���3��Р��6'VffW%���U�V���r��6'VffW%���R��66������bW6W"7V6�fVB'VffW"6��R��F�B6�V6�6��R���b��6'VffW%���R����6'VffW%���U�V���r����������2&V�FVB7GVfb�&�B'VffW"֖v�B7F��6�F��6�R�2FF��f�6���G7G&V҆vf2�����2�6���VffW"�vf2��6'VffW"��6'VffW%���U�V���r����6fU���f�W2�vf2����b���2�����6�RG�R�fF�W'&���&WGW&���3��Т�6'VffW"����3���66������3���6'VffW%���U�V���r��6'VffW%���R��66������bW6W"7V6�fVB'VffW"6��R��F�B6�V6�6��R���b��6'VffW%���R����6'VffW%���U�V���r���������b�vg�w&�FU�7Fu�WF�F�2����w&�FR�C2FrF�F�R&�G7G&V����f���C7Fu�&�FU��vg������2�6���VffW"�vf2��6'VffW"��6'VffW%���U�V���r������b���2����&WGW&���3��Т�66������3��Т6�b �����6�7BVB�vf2�������W%�V������6�7BW�vf2�������W%�FF������6�7B���vf2�����&��V�W"�6�6��5�W%�&����VB�W���F�&�GW&F������GW&F���6fr�6��&FU�WC���tb�vf2�&g&�3�E�"�vf2�����&��V�W"����tb�vf2�'6�6��5�W%�&��E�"�6�6��5�W%�&�����tb�vf2�&V��W"FV���E�"�VB����tb�vf2�&V��W"FF���E�"�W����tb�vf2�'6��6���B�Vr��"���6fr�6��&FU��GW&F������tb�vf2�&GW&F���r6V5�"�GW&F�����Т6V��`�&WGW&��66����Р�򢢢����������������������������������������������������������������������������6R������g&VW2��W&��'VffW'0��������������������������������������������������������������������������𠦖������6R�����&�f�w2�vg������&WB����b�vgbbvg�6�75�����������FW&��f�w2�6�7Bvf2�vg���W&��f�w3��vg�6�75�����b����vf2�vf2�6�75��������&WB����Т�b����vf2���vf2�����E�&��V66W76gV����vf2�6�75�����F��2&�F��v��g&VR����vBFF��vf2��F�V�g&VRvf3���g&VVvf2�vf2���vg���W&��f�w2�����Т�b�vg������FVE�g���vg������FVE�g���g&VR�vg���ТТ&WGW&�&WC��Р�򢢢����������������������������������������������������������������f�6���W&���2'VffW'2��g&VR��W&��'VffW'2���������������������������������������������������������������������bDU$T4DTE�%�%4�UDU��U�T�dT@���4DT4�������U���������&�f�w2�vg�V��v�B6�"��6'VffW"����6'VffW%���R���6V�P�6V��`����������U���������&�f�w2�vg�V��v�B6�"��6'VffW"����6'VffW%���R������6�7B&WB������U��6��vg��6'VffW"��6'VffW%���R�����f������6R�vg����&WGW&�&WC��Р�򢢢����������������������������������������������������������������w&�FRd%"����VFW"���C2fW'6��Fr��b6�VBf�������������������������������������������������������������������������5�w5��B�����&�f�w2�vg�d���g7G&Vғ���f�����5�w5��B�����&�f�w2�vg�d���g7G&VҐ������FW&��f�w2�vf3��6W76��6�f�u�6�7B�6fs���b��5����&�f�w5�ƖB�vg����&WGW&㰢Тvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����&WGW&㰢Т6fr�fvf2�6fs���b�6fr�w&�FU���r���&WGW&㰢Т�w&�FR����VFW"v�����b�g7G&V�bbg6VV��g7G&V��4TT��UB������&2�WEf'%Fr�vg�g7G&Vғ��7v�F6��&2���FVfV�������'&V����66R���U%$�b�vf2�$W'&��6���BWFFR��Fr�����'&V����66R���U%$�b�vf2�$W'&��6���BWFFR��Fr�f���B6VV�&������'&V����66R���U%$�b�vf2�$W'&��6���BWFFR��Fr�f���B&VF&������'&V���ТЧР��7FF�2�������E�FW&��f�w2����FW&��f�w2�vf2�����b����vf2��&WGW&�����vf2�6fr�'%���&�G&FU�FW�����B�����vf2�6fr�'%����G&FU�FW��3���BB�����vf2�6fr�V6�U��F�U�ǒ���vf2�6fr���&W��v�����vf2�6fr���V�6������vf2�7e����f�U������vf2�7e����f�U������vf2�7e���W'&V�7FW���C��vf2�7e���W'&V�7FW���C��vf2�7e���6�����W"�����F�R&V6�f���������5��V��R�T�DT����DDT�����T�DT�����W&��V��W"FV����F�V�vR�fRF�FB�DDT�������&V6W6R�F�RSR�5B�W&��Ssb�5Bw&��FV6�W2F��S"6��2�F�7���W6��RF�RSsb6��26V�W&VBV�W"F��2w&����vR�VBF�R&Wf��2w&��f�F�Rf�'7B#��6��2��&��Ғ����F�R��Bw&��f�F�R��B#��6��2��B�6�&��bF��2�2�7@��w&����6�vR�VBF�Bv�F�#��6��2F���R7W&RvR6��V��RF�RSsb6��2vR&R��W&W7FVB�����vf2�7e���e���5��V��R�T�DT����DDT����vf2�7e���e���R�T�DT����5DDT����vRB��WBv�F�F��2��w2��vf2�������W%�FF�����vf2�������W%�V���T�DT�����vf2���r�F�������vf2���r��Ɨv����R���vf2���r��Ɨ66�������vf2�D��������D�������b����vf2�D���&WGW&������&RW'&�6�W26���&RV��&FVB��������vf2�7e�r�vFF�������&W��v��B�����b����vf2�7e�r�vFF���&WGW&����Т&WGW&���Р�����Ɨ�R�2V��W"���bDU$T4DTE�%�%4�UDU��U�T�dT@�7FF�0�6V�P�6V��`��������E�������&�f�w2�vg����F�6&��R����F�6&�f�F���BW�6WF��2����WB�vg��6��V������&�f�w2�����vg�6�75���������v�&�f�w2�6WBFVfV�2�W&Rf����W&�f�W2���6VR���f�FW67&�F�����6WB��VvW"f�W2F��F���F�B��v��6�WFRF�P��&W7Bf�R�T�U52F�R6���&�&�26WB�@����F�Rf�R�2���W"�����vg�7G&�7E����%����Ӱ��vg��FR��E�UC��vg���v������vg�6��&FU��CC��vg���6��V��#��vg���6��2�����%�TӰ��vg�w&�FU���r���vg�VƗG�����vg�6��E��6�2�6��E��6����WC��vg�7V&&�6���������vg��w76g&W���vg���v�76g&W���vg��w77v�GF�����vg���v�77v�GF������vg�d%"�f'%�fc��vg�d%%��C��vg�d%%�V�&�G&FU�2�#���vg�d%%���&�G&FU�2���vg�d%%����G&FU�2���vg�d%%�&E�������vg�V�������vg�V������B�����vg��f�������vg�GF6�F�&R����vg�GF6�F�&U������vg�66����vg�66��VgB���vg�66���v�B����vg�D�7W'fR����vg�D�G�R����FVfV����6WB������E�&����"�WV��VF�727W'fR��vg�F��V��F�f�G�������g6WB��vg�F���R����vg�W6UFV�������vg���W$6�&F�������vg�f��&W��v�����vg�FV6�U��F�U�ǒ����vg�6��F�֗�F��2�ׂ���vg�6��F�֗�F��2��6F�r���vg�6��F�֗�F��2�6R����vg�&W6WB����vg�w&�FU�7Fu�WF�F�2����vg�&W�B�V'Vvb�f���W�E�Vc��vg�&W�B�'&�b�f���W�E�Vc��vg�&W�B�6vb�f���W�E�Vc���vg���W&��f�w2����������FW&��f�w2������b�����E�FW&��f�w2�vg���W&��f�w2�����g&VVvf2�vg���W&��f�w2���vg���W&��f�w2���&WGW&����Т&WGW&���Р������&�f�w2������B�f���������&�f�w2�vg����&WC��������&������vg�����������&�f�w2�����b�vg�����&WGW&������&WB�����E���vg����b�&WB����g&VR�vg���&WGW&�����Р�vg������FVE�g���&WGW&�vg��Р��򢢢������������������������������������������������������������������������6�R6���7FF�7F�70����&�W'B�VvV��#��������������������������������������������������������������������������������7F�&��W6VB&�G&FR��W�W3����R�2F�vV�v�BF�V�F�6�V�FRF�RfW&vR&�G&FR���'0����&�G&FR���6W3���F�W&R&RB�6�&�&�G&FR���6W2��2F�R7V6����p��&g&VRf��B"v��6��2�B�6�&�F�֗�v�F�d%"�R�2f�&�FFV��������7FW&V��FW3�������W"��gB��v�BV��VBg&�0����Ԓ��W"��gB��v�B���V��G�V��VBg&�0��#����W"�֖B��FRV��VBg&�0��3��Ԓ��W"�֖B��FR���V��G�V��VBg&�0����C���W"�V��VBg&�0�����������G&FU�2�6�7B����&�f�w2�vg���&�G&FU�5�EҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��������b�6fr�g&VU���B���f�������C������&�G&FU�5�������&�G&FU�5���6fr�fu��G&FS��ТV�R��f�������C������&�G&FU�5����&�G&FU�&��6fr�fW'6��ն��Ӱ�ТТЧР��f������G&FU�B�6�7B����&�f�w2�vg���&�G&FU����EҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��V�&W7V��6�7B�6�7BV��fvf2�������������b�6fr�g&VU���B���f�������C�������&�G&FU���������Т&�G&FU������V��&�G&FU���V��U�E�ճEӰ�ТV�R��f�������C�������&�G&FU�������V��&�G&FU���V��U�E���ճEӰ�ТТТЧР��f�����FW&V��FU�B�6�7B����&�f�w2�vg���7F�FU����EҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����V�&W7V��6�7B�6�7BV��fvf2������������f�������C�������7F�FU�������V��&�G&FU���V��U�E�Uն�Ӱ�ТТЧР���f������G&FU�FW&V��FU�B�6�7B����&�f�w2�vg���&�G&FU�F�FU����EճEҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��V�&W7V��6�7B�6�7BV��fvf2������������������b�6fr�g&VU���B���f�������C������f�������C�������&�G&FU�F�FU�����ն�����Тf�������C�������&�G&FU�F�FU����ն���V��&�G&FU���V��U�E�ն�Ӱ�ТТV�R��f�������C�������f�������C�������&�G&FU�F�FU�����ն���V��&�G&FU���V��U�E���ն�Ӱ�ТТТТЧР��f������6���U�B�6�7B����&�f�w2�vg���'G�U����eҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����V�&W7V��6�7B�6�7BV��fvf2������������f�������c�������'G�U�������V��&�G&FU��6�G�U�E�Uն�Ӱ�ТТЧР���f������G&FU��6���U�B�6�7B����&�f�w2�vg���&�G&FU�G�U����EճeҐ����b��5����&�f�w5�ƖB�vg�������FW&��f�w26�7B�6�7Bvf2�vg���W&��f�w3���b��5���FW&��f�w5�ƖB�vf2����6W76��6�f�u�6�7B�6�7B6fr�fvf2�6fs��V�&W7V��6�7B�6�7BV��fvf2���������������b�6fr�g&VU���B���f�������C�������f�������c�������&�G&FU�G�U�����ն�����ТТf�������c�������&�G&FU�G�U����ն���V��&�G&FU��6�G�U�E�ն�Ӱ�ТТV�R��f�������C�������f�������c�������&�G&FU�G�U�����ն���V��&�G&FU��6�G�U�E���ն�Ӱ�ТТТТЧР��V�������￿