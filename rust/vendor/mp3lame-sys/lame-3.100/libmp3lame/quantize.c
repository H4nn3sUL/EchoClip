/*
 * MP3 quantization
 *
 *      Copyright (c) 1999-2000 Mark Taylor
 *      Copyright (c) 1999-2003 Takehiro Tominaga
 *      Copyright (c) 2000-2011 Robert Hegemann
 *      Copyright (c) 2001-2005 Gabriel Bouvigne
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.     See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

/* $Id: quantize.c,v 1.219 2017/08/02 19:48:05 robert Exp $ */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include "lame.h"
#include "machine.h"
#include "encoder.h"
#include "util.h"
#include "quantize_pvt.h"
#include "reservoir.h"
#include "bitstream.h"
#include "vbrquantize.h"
#include "quantize.h"
#ifdef HAVE_XMMINTRIN_H
#include "vector/lame_intrin.h"
#endif




/* convert from L/R <-> Mid/Side */
static void
ms_convert(III_side_info_t * l3_side, int gr)
{
    int     i;
    for (i = 0; i < 576; ++i) {
        FLOAT   l, r;
        l = l3_side->tt[gr][0].xr[i];
        r = l3_side->tt[gr][1].xr[i];
        l3_side->tt[gr][0].xr[i] = (l + r) * (FLOAT) (SQRT2 * 0.5);
        l3_side->tt[gr][1].xr[i] = (l - r) * (FLOAT) (SQRT2 * 0.5);
    }
}

/************************************************************************
 *
 *      init_outer_loop()
 *  mt 6/99
 *
 *  initializes cod_info, scalefac and xrpow
 *
 *  returns 0 if all energies in xr are zero, else 1
 *
 ************************************************************************/

static void
init_xrpow_core_c(gr_info * const cod_info, FLOAT xrpow[576], int upper, FLOAT * sum)
{
    int     i;
    FLOAT   tmp;
    *sum = 0;
    for (i = 0; i <= upper; ++i) {
        tmp = fabs(cod_info->xr[i]);
        *sum += tmp;
        xrpow[i] = sqrt(tmp * sqrt(tmp));

        if (xrpow[i] > cod_info->xrpow_max)
            cod_info->xrpow_max = xrpow[i];
    }
}





void
init_xrpow_core_init(lame_internal_flags * const gfc)
{
    gfc->init_xrpow_core = init_xrpow_core_c;

#if defined(HAVE_XMMINTRIN_H)
    if (gfc->CPU_features.SSE)
        gfc->init_xrpow_core = init_xrpow_core_sse;
#endif
#ifndef HAVE_NASM
#ifdef MIN_ARCH_SSE
    gfc->init_xrpow_core = init_xrpow_core_sse;
#endif
#endif
}



static int
init_xrpow(lame_internal_flags * gfc, gr_info * const cod_info, FLOAT xrpow[576])
{
    FLOAT   sum = 0;
    int     i;
    int const upper = cod_info->max_nonzero_coeff;

    assert(xrpow != NULL);
    cod_info->xrpow_max = 0;

    /*  check if there is some energy we have to quantize
     *  and calculate xrpow matching our fresh scalefactors
     */
    assert(0 <= upper && upper <= 575);
    memset(&(xrpow[upper]), 0, (576 - upper) * sizeof(xrpow[0]));


    gfc->init_xrpow_core(cod_info, xrpow, upper, &sum);

    /*  return 1 if we have something to quantize, else 0
     */
    if (sum > (FLOAT) 1E-20) {
        int     j = 0;
        if (gfc->sv_qnt.substep_shaping & 2)
            j = 1;

        for (i = 0; i < cod_info->psymax; i++)
            gfc->sv_qnt.pseudohalf[i] = j;

        return 1;
    }

    memset(&cod_info->l3_enc[0], 0, sizeof(int) * 576);
    return 0;
}





/*
Gabriel Bouvigne feb/apr 2003
Analog silence detection in partitionned sfb21
or sfb12 for short blocks

From top to bottom of sfb, changes to 0
coeffs which are below ath. It stops on the first
coeff higher than ath.
*/
static void
psfb21_analogsilence(lame_internal_flags const *gfc, gr_info * const cod_info)
{
    ATH_t const *const ATH = gfc->ATH;
    FLOAT  *const xr = cod_info->xr;

    if (cod_info->block_type != SHORT_TYPE) { /* NORM, START or STOP type, but not SHORT blocks */
        int     gsfb;
        int     stop = 0;
        for (gsfb = PSFB21 - 1; gsfb >= 0 && !stop; gsfb--) {
            int const start = gfc->scalefac_band.psfb21[gsfb];
            int const end = gfc->scalefac_band.psfb21[gsfb + 1];
            int     j;
            FLOAT   ath21;
            ath21 = athAdjust(ATH->adjust_factor, ATH->psfb21[gsfb], ATH->floor, 0);

            if (gfc->sv_qnt.longfact[21] > 1e-12f)
                ath21 *= gfc->sv_qnt.longfact[21];

            for (j = end - 1; j >= start; j--) {
                if (fabs(xr[j]) < ath21)
                    xr[j] = 0;
                else {
                    stop = 1;
                    break;
                }
            }
        }
    }
    else {
        /*note: short blocks coeffs are reordered */
        int     block;
        for (block = 0; block < 3; block++) {

            int     gsfb;
            int     stop = 0;
            for (gsfb = PSFB12 - 1; gsfb >= 0 && !stop; gsfb--) {
                int const start = gfc->scalefac_band.s[12] * 3 +
                    (gfc->scalefac_band.s[13] - gfc->scalefac_band.s[12]) * block +
                    (gfc->scalefac_band.psfb12[gsfb] - gfc->scalefac_band.psfb12[0]);
                int const end =
                    start + (gfc->scalefac_band.psfb12[gsfb + 1] - gfc->scalefac_band.psfb12[gsfb]);
                int     j;
                FLOAT   ath12;
                ath12 = athAdjust(ATH->adjust_factor, ATH->psfb12[gsfb], ATH->floor, 0);

                if (gfc->sv_qnt.shortfact[12] > 1e-12f)
                    ath12 *= gfc->sv_qnt.shortfact[12];

                for (j = end - 1; j >= start; j--) {
                    if (fabs(xr[j]) < ath12)
                        xr[j] = 0;
                    else {
                        stop = 1;
                        break;
                    }
                }
            }
        }
    }

}





static void
init_outer_loop(lame_internal_flags const *gfc, gr_info * const cod_info)
{
    SessionConfig_t const *const cfg = &gfc->cfg;
    int     sfb, j;
    /*  initialize fresh cod_info
     */
    cod_info->part2_3_length = 0;
    cod_info->big_values = 0;
    cod_info->count1 = 0;
    cod_info->global_gain = 210;
    cod_info->scalefac_compress = 0;
    /* mixed_block_flag, block_type was set in psymodel.c */
    cod_info->table_select[0] = 0;
    cod_info->table_select[1] = 0;
    cod_info->table_select[2] = 0;
    cod_info->subblock_gain[0] = 0;
    cod_info->subblock_gain[1] = 0;
    cod_info->subblock_gain[2] = 0;
    cod_info->subblock_gain[3] = 0; /* this one is always 0 */
    cod_info->region0_count = 0;
    cod_info->region1_count = 0;
    cod_info->preflag = 0;
    cod_info->scalefac_scale = 0;
    cod_info->count1table_select = 0;
    cod_info->part2_length = 0;
    if (cfg->samplerate_out <= 8000) {
      cod_info->sfb_lmax = 17;
      cod_info->sfb_smin = 9;
      cod_info->psy_lmax = 17;
    }
    else {
      cod_info->sfb_lmax = SBPSY_l;
      cod_info->sfb_smin = SBPSY_s;
      cod_info->psy_lmax = gfc->sv_qnt.sfb21_extra ? SBMAX_l : SBPSY_l;
    }
    cod_info->psymax = cod_info->psy_lmax;
    cod_info->sfbmax = cod_info->sfb_lmax;
    cod_info->sfbdivide = 11;
    for (sfb = 0; sfb < SBMAX_l; sfb++) {
        cod_info->width[sfb]
            = gfc->scalefac_band.l[sfb + 1] - gfc->scalefac_band.l[sfb];
        cod_info->window[sfb] = 3; /* which is always 0. */
    }
    if (cod_info->block_type == SHORT_TYPE) {
        FLOAT   ixwork[576];
        FLOAT  *ix;

        cod_info->sfb_smin = 0;
        cod_info->sfb_lmax = 0;
        if (cod_info->mixed_block_flag) {
            /*
             *  MPEG-1:      sfbs 0-7 long block, 3-12 short blocks
             *  MPEG-2(.5):  sfbs 0-5 long block, 3-12 short blocks
             */
            cod_info->sfb_smin = 3;
            cod_info->sfb_lmax = cfg->mode_gr * 2 + 4;
        }
        if (cfg->samplerate_out <= 8000) {
            cod_info->psymax
                = cod_info->sfb_lmax
                + 3 * (9 - cod_info->sfb_smin);
            cod_info->sfbmax = cod_info->sfb_lmax + 3 * (9 - cod_info->sfb_smin);
        }
        else {
            cod_info->psymax
                = cod_info->sfb_lmax
                + 3 * ((gfc->sv_qnt.sfb21_extra ? SBMAX_s : SBPSY_s) - cod_info->sfb_smin);
            cod_info->sfbmax = cod_info->sfb_lmax + 3 * (SBPSY_s - cod_info->sfb_smin);
        }
        cod_info->sfbdivide = cod_info->sfbmax - 18;
        cod_info->psy_lmax = cod_info->sfb_lmax;
        /* re-order the short blocks, for more efficient encoding below */
        /* By Takehiro TOMINAGA */
        /*
           Within each scalefactor band, data is given for successive
           time windows, beginning with window 0 and ending with window 2.
           Within each window, the quantized values are then arranged in
           order of increasing frequency...
         */
        ix = &cod_info->xr[gfc->scalefac_band.l[cod_info->sfb_lmax]];
        memcpy(ixwork, cod_info->xr, 576 * sizeof(FLOAT));
        for (sfb = cod_info->sfb_smin; sfb < SBMAX_s; sfb++) {
            int const start = gfc->scalefac_band.s[sfb];
            int const end = gfc->scalefac_band.s[sfb + 1];
            int     window, l;
            for (window = 0; window < 3; window++) {
                for (l = start; l < end; l++) {
                    *ix++ = ixwork[3 * l + window];
                }
            }
        }

        j = cod_info->sfb_lmax;
        for (sfb = cod_info->sfb_smin; sfb < SBMAX_s; sfb++) {
            cod_info->width[j] = cod_info->width[j + 1] = cod_info->width[j + 2]
                = gfc->scalefac_band.s[sfb + 1] - gfc->scalefac_band.s[sfb];
            cod_info->window[j] = 0;
            cod_info->window[j + 1] = 1;
            cod_info->window[j + 2] = 2;
            j += 3;
        }
    }

    cod_info->count1bits = 0;
    cod_info->sfb_partition_table = nr_of_sfb_block[0][0];
    cod_info->slen[0] = 0;
    cod_info->slen[1] = 0;
    cod_info->slen[2] = 0;
    cod_info->slen[3] = 0;

    cod_info->max_nonzero_coeff = 575;

    /*  fresh scalefactors are all zero
     */
    memset(cod_info->scalefac, 0, sizeof(cod_info->scalefac));

    if (cfg->vbr != vbr_mt && cfg->vbr != vbr_mtrh && cfg->vbr != vbr_abr && cfg->vbr != vbr_off) {
        psfb21_analogsilence(gfc, cod_info);
    }
}



/************************************************************************
 *
 *      bin_search_StepSize()
 *
 *  author/date??
 *
 *  binary step size search
 *  used by outer_loop to get a quantizer step size to start with
 *
 ************************************************************************/

typedef enum {
    BINSEARCH_NONE,
    BINSEARCH_UP,
    BINSEARCH_DOWN
} binsearchDirection_t;

static int
bin_search_StepSize(lame_internal_flags * const gfc, gr_info * const cod_info,
                    int desired_rate, const int ch, const FLOAT xrpow[576])
{
    int     nBits;
    int     CurrentStep = gfc->sv_qnt.CurrentStep[ch];
    int     flag_GoneOver = 0;
    int const start = gfc->sv_qnt.OldValue[ch];
    binsearchDirection_t Direction = BINSEARCH_NONE;
    cod_info->global_gain = start;
    desired_rate -= cod_info->part2_length;

    assert(CurrentStep);
    for (;;) {
        int     step;
        nBits = count_bits(gfc, xrpow, cod_info, 0);

        if (CurrentStep == 1 || nBits == desired_rate)
            break;      /* nothing to adjust anymore */

        if (nBits > desired_rate) {
            /* increase Quantize_StepSize */
            if (Direction == BINSEARCH_DOWN)
                flag_GoneOver = 1;

            if (flag_GoneOver)
                CurrentStep /= 2;
            Direction = BINSEARCH_UP;
            step = CurrentStep;
        }
        else {
            /* decrease Quantize_StepSize */
            if (Direction == BINSEARCH_UP)
                flag_GoneOver = 1;

            if (flag_GoneOver)
                CurrentStep /= 2;
            Direction = BINSEARCH_DOWN;
            step = -CurrentStep;
        }
        cod_info->global_gain += step;
        if (cod_info->global_gain < 0) {
            cod_info->global_gain = 0;
            flag_GoneOver = 1;
        }
        if (cod_info->global_gain > 255) {
            cod_info->global_gain = 255;
            flag_GoneOver = 1;
        }
    }

    assert(cod_info->global_gain >= 0);
    assert(cod_info->global_gain < 256);

    while (nBits > desired_rate && cod_info->global_gain < 255) {
        cod_info->global_gain++;
        nBits = count_bits(gfc, xrpow, cod_info, 0);
    }
    gfc->sv_qnt.CurrentStep[ch] = (start - cod_info->global_gain >= 4) ? 4 : 2;
    gfc->sv_qnt.OldValue[ch] = cod_info->global_gain;
    cod_info->part2_3_length = nBits;
    return nBits;
}




/************************************************************************
 *
 *      trancate_smallspectrums()
 *
 *  Takehiro TOMINAGA 2002-07-21
 *
 *  trancate smaller nubmers into 0 as long as the noise threshold is allowed.
 *
 ************************************************************************/
static int
floatcompare(const void *v1, const void *v2)
{
    const FLOAT *const a = v1, *const b = v2;
    if (*a > *b)
        return 1;
    if (*a < *b)
        return -1;
    return 0;
}

static void
trancate_smallspectrums(lame_internal_flags const *gfc,
                        gr_info * const gi, const FLOAT * const l3_xmin, FLOAT * const work)
{
    int     sfb, j, width;
    FLOAT   distort[SFBMAX];
    calc_noise_result dummy;

    if ((!(gfc->sv_qnt.substep_shaping & 4) && gi->block_type == SHORT_TYPE)
        || gfc->sv_qnt.substep_shaping & 0x80)
        return;
    (void) calc_noise(gi, l3_xmin, distort, &dummy, 0);
    for (j = 0; j < 576; j++) {
        FLOAT   xr = 0.0;
        if (gi->l3_enc[j] != 0)
            xr = fabs(gi->xr[j]);
        work[j] = xr;
    }

    j = 0;
    sfb = 8;
    if (gi->block_type == SHORT_TYPE)
        sfb = 6;
    do {
        FLOAT   allowedNoise, trancateThreshold;
        int     nsame, start;

        width = gi->width[sfb];
        j += width;
        if (distort[sfb] >= 1.0)
            continue;

        qsort(&work[j - width], width, sizeof(FLOAT), floatcompare);
        if (EQ(work[j - 1], 0.0))
            continue;   /* all zero sfb */

        allowedNoise = (1.0 - distort[sfb]) * l3_xmin[sfb];
        trancateThreshold = 0.0;
        start = 0;
        do {
            FLOAT   noise;
            for (nsame = 1; start + nsame < width; nsame++)
                if (NEQ(work[start + j - width], work[start + j + nsame - width]))
                    break;

            noise = work[start + j - width] * work[start + j - width] * nsame;
            if (allowedNoise < noise) {
                if (start != 0)
                    trancateThreshold = work[start + j - width - 1];
                break;
            }
            allowedNoise -= noise;
            start += nsame;
        } while (start < width);
        if (EQ(trancateThreshold, 0.0))
            continue;

/*      printf("%e %e %e\n", */
/*             trancateThreshold/l3_xmin[sfb], */
/*             trancateThreshold/(l3_xmin[sfb]*start), */
/*             trancateThreshold/(l3_xmin[sfb]*(start+width)) */
/*          ); */
/*      if (trancateThreshold > 1000*l3_xmin[sfb]*start) */
/*          trancateThreshold = 1000*l3_xmin[sfb]*start; */

        do {
            if (fabs(gi->xr[j - width]) <= trancateThreshold)
                gi->l3_enc[j - width] = 0;
        } while (--width > 0);
    } while (++sfb < gi->psymax);

    gi->part2_3_length = noquant_count_bits(gfc, gi, 0);
}


/*************************************************************************
 *
 *      loop_break()
 *
 *  author/date??
 *
 *  Function: Returns zero if there is a scalefac which has not been
 *            amplified. Otherwise it returns one.
 *
 *************************************************************************/

inline static int
loop_break(const gr_info * const cod_info)
{
    int     sfb;

    for (sfb = 0; sfb < cod_info->sfbmax; sfb++)
        if (cod_info->scalefac[sfb]
            + cod_info->subblock_gain[cod_info->window[sfb]] == 0)
            return 0;

    return 1;
}




/*  mt 5/99:  Function: Improved calc_noise for a single channel   */

/*************************************************************************
 *
 *      quant_compare()
 *
 *  author/date??
 *
 *  several different codes to decide which quantization is better
 *
 *************************************************************************/

static double
penalties(double noise)
{
    return FAST_LOG10(0.368 + 0.632 * noise * noise * noise);
}

static double
get_klemm_noise(const FLOAT * distort, const gr_info * const gi)
{
    int     sfb;
    double  klemm_noise = 1E-37;
    for (sfb = 0; sfb < gi->psymax; sfb++)
        klemm_noise += penalties(distort[sfb]);

    return Max(1e-20, klemm_noise);
}

inline static int
quant_compare(const int quant_comp,
              const calc_noise_result * const best,
              calc_noise_result * const calc, const gr_info * const gi, const FLOAT * distort)
{
    /*
       noise is given in decibels (dB) relative to masking thesholds.

       over_noise:  ??? (the previous comment is fully wrong)
       tot_noise:   ??? (the previous comment is fully wrong)
       max_noise:   max quantization noise

     */
    int     better;

    switch (quant_comp) {
    default:
    case 9:{
            if (best->over_count > 0) {
                /* there are distorted sfb */
                better = calc->over_SSD <= best->over_SSD;
                if (calc->over_SSD == best->over_SSD)
                    better = calc->bits < best->bits;
            }
            else {
                /* no distorted sfb */
                better = ((calc->max_noise < 0) &&
                          ((calc->max_noise * 10 + calc->bits) <=
                           (best->max_noise * 10 + best->bits)));
            }
            break;
        }

    case 0:
        better = calc->over_count < best->over_count
            || (calc->over_count == best->over_count && calc->over_noise < best->over_noise)
            || (calc->over_count == best->over_count &&
                EQ(calc->over_noise, best->over_noise) && calc->tot_noise < best->tot_noise);
        break;

    case 8:
        calc->max_noise = get_klemm_noise(distort, gi);
        /*lint --fallthrough */
    case 1:
        better = calc->max_noise < best->max_noise;
        break;
    case 2:
        better = calc->tot_noise < best->tot_noise;
        break;
    case 3:
        better = (calc->tot_noise < best->tot_noise)
            && (calc->max_noise < best->max_noise);
        break;
    case 4:
        better = (calc->max_noise <= 0.0 && best->max_noise > 0.2)
            || (calc->max_noise <= 0.0 &&
                best->max_noise < 0.0 &&
                best->max_noise > calc->max_noise - 0.2 && calc->tot_noise < best->tot_noise)
            || (calc->max_noise <= 0.0 &&
                best->max_noise > 0.0 &&
                best->max_noise > calc->max_noise - 0.2 &&
                calc->tot_noise < best->tot_noise + best->over_noise)
            || (calc->max_noise > 0.0 &&
                best->max_noise > -0.05 &&
                best->max_noise > calc->max_noise - 0.1 &&
                calc->tot_noise + calc->over_noise < best->tot_noise + best->over_noise)
            || (calc->max_noise > 0.0 &&
                best->max_noise > -0.1 &&
                best->max_noise > calc->max_noise - 0.15 &&
                calc->tot_noise + calc->over_noise + calc->over_noise <
                best->tot_noise + best->over_noise + best->over_noise);
        break;
    case 5:
        better = calc->over_noise < best->over_noise
            || (EQ(calc->over_noise, best->over_noise) && calc->tot_noise < best->tot_noise);
        break;
    case 6:
        better = calc->over_noise < best->over_noise
            || (EQ(calc->over_noise, best->over_noise) &&
                (calc->max_noise < best->max_noise
                 || (EQ(calc->max_noise, best->max_noise) && calc->tot_noise <= best->tot_noise)
                ));
        break;
    case 7:
        better = calc->over_count < best->over_count || calc->over_noise < best->over_noise;
        break;
    }


    if (best->over_count == 0) {
        /*
           If no distorted bands, only use this quantization
           if it is better, and if it uses less bits.
           Unfortunately, part2_3_length is sometimes a poor
           estimator of the final size at low bitrates.
         */
        better = better && calc->bits < best->bits;
    }


    return better;
}



/*************************************************************************
 *
 *          amp_scalefac_bands()
 *
 *  author/date??
 *
 *  Amplify the scalefactor bands that violate the masking threshold.
 *  See ISO 11172-3 Section C.1.5.4.3.5
 *
 *  distort[] = noise/masking
 *  distort[] > 1   ==> noise is not masked
 *  distort[] < 1   ==> noise is masked
 *  max_dist = maximum value of distort[]
 *
 *  Three algorithms:
 *  noise_shaping_amp
 *        0             Amplify all bands with distort[]>1.
 *
 *        1             Amplify all bands with distort[] >= max_dist^(.5);
 *                     ( 50% in the db scale)
 *
 *        2             Amplify first band with distort[] >= max_dist;
 *
 *
 *  For algorithms 0 and 1, if max_dist < 1, then amplify all bands
 *  with distort[] >= .95*max_dist.  This is to make sure we always
 *  amplify at least one band.
 *
 *
 *************************************************************************/
static void
amp_scalefac_bands(lame_internal_flags * gfc,
                   gr_info * const cod_info, FLOAT const *distort, FLOAT xrpow[576], int bRefine)
{
    SessionConfig_t const *const cfg = &gfc->cfg;
    int     j, sfb;
    FLOAT   ifqstep34, trigger;
    int     noise_shaping_amp;

    if (cod_info->scalefac_scale == 0) {
        ifqstep34 = 1.29683955465100964055; /* 2**(.75*.5) */
    }
    else {
        ifqstep34 = 1.68179283050742922612; /* 2**(.75*1) */
    }

    /* compute maximum value of distort[]  */
    trigger = 0;
    for (sfb = 0; sfb < cod_info->sfbmax; sfb++) {
        if (trigger < distor�������ם￼�mM	5at�(������������������Ё�Ʌ��	��l�t����Ё���}���l�l�����Ё������l�l�����Ё������l��)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}����(����1=P�����ͭ���}��ݕ���������Ѐ����������Ѐ�����Ȱ����������Ѐ����������}ͥ��������������Ѐ�����ٜ���ሰ�������(������ش�Ʌѕ}��������������������ѕ}�����(�����ٜ����Ʌ��	������������ٜ��������񵽑�}��((��������Ʌ������������Ʌ��	����(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ�������������ሀ􁽹}������������������m�����ٜ���Ȱ���������������������}��������}�����5A}5}5M}1H��������������������ٕ��������}ͥ�����Ȥ�������������ɕ�Ս�}ͥ���������m����������Ʌѥ�m�����ٜ���ሤ��������������������Ȁ�����쁍��ፙ��񍡅�������쀬����������������������������������}�����􀙝����}ͥ����m��m��t�(�������������������}�����񉱽��}������!=IQ}QeA��쀼��9=I4��MQIP��ȁMQ=@�������(��������������������Ѐ�������Ā�����̸Ԁ����m��m��t���������������(������������������ͭ���}��ݕ����􁝙����Źй��ͭ}����Ѐ�������(���������������������������͔����������������������Ѐ�������Ā�����̸Ԁ����m��m��t���������������������������������ͭ���}��ݕ����􁝙����Źй��ͭ}�����͡����������(�������������������������������Źй��ͭ���}��ݕȀ��ܠ�������ͭ���}��ݕ��������Ĥ�(���������������������������������}�������������������������m��t�􁍅��}ᵥ��������Ʌѥ�m��m��t�����}��������ᵥ�m��m��t�������������������������m��t�(����������������������}ͥ��������(���������������}���m��m��t����(�����������������􁵅����m��m��t���������������������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍������������������������������	��m��������������ѕ}���������������������������������������m��m��t������	��m��������������ѕ}����������������������������m��m��t��􁉥����������������������������������}���m��m��t�ᵅ����m��m��t�(�������������������}���m��m��t�􁵅����m��m��t�(��������􀀀�����������������ȁ�����(����􀀀���������������������ȁ�Ȁ��((����ɕ�ɸ�������}ͥ�������)��ѥ��ٽ��)���ɕ���}�Ʌѕ�䡱���}��ѕɹ��}����́����������(���������������������1=P���ᵥ�l�l�mM	5at���������Ё���}���l�l�����Ё������l�l��)�����M����������}Ё���������������􀙝���񍙜�������Ѐ�����Ȱ�����͙��������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍���������������������������������������􀙝����}ͥ����m��m��t�������������1=P����ᵥ���}ᵥ�m��m��t���������������Ȁ�͙�������ᝤ���}�����͙����(������������������ᵥ����������������͙����͙����M	5a}����M	5a}��(�������������������񉱽��}������M!=IQ}QeA���������������������Ȁ�͙��􁝤����}͵�������	5a}��͙����������������������������ᵥ����������������͙����͙����M	5a}̀��M	5a}�(����������������������ᵥ����������������͙����͙����M	5a}̀��M	5a}�(����������������������ᵥ����������������͙����͙����M	5a}̀��M	5a}�(������������������������������������������������m��m��t���ࡵ��}���m��m��t����䀨�������m��m��t�����������������(�������������������������������������������������������������������������(��(��������Y	I}�ѕɅѥ��}������(��(�������́Ѽ�����������܁���䁉����ɔ����������ȁ������Ʌ�ձ�������������(����Ѽ���Ё��������х�������ѥ�����������ɽ�ɥ�є�����є�ݥ���ѡ�����(��������͕����ȁ���ѥ�������ɠ�����(����I�����!��������������؁ɕ��є(��(��������������������������������������������������������������������������()ٽ��)Y	I}���}�ѕɅѥ��}���������}��ѕɹ��}����̀������������1=P���l�l��(����������������������������1=P�������Ʌѥ�l��������%%%}��}Ʌѥ��Ʌѥ�l�l��)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}��������1=P�����ᵥ�l�l�mM	5at�(����1=P����������������Ѐ����������l��������Ѐ�����Ʌ��	��l�t�������Ѐ�������}����������Ѐ��������������Ѐ�������}���l�l���������l�l��������Ѐ��������}����������Ѐ���������Ȱ�������}ͥ����������%%%}ͥ��}����}Ѐ��������ͥ���􀙝����}ͥ���(����������}ͥ�������	I}���}�ɕ��ɔ����������������Ʌѥ���Ʌѥ��(���������������������������������������ᵥ����Ʌ��	�������}�����������������̤�(�����������������������������������������(������Ȁ�����(���������������ѥ锁�Ʌ�ձ�́ݥѠ���ݕ�����������յ��ȁ������(�����������((�����������}������(����������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ������������������Ȁ�����쁍��ፙ��񍡅�������쁍������������������������Ѐ����ɕ�(��������������������������������}�����􀙰�ͥ�������m��t�(���������������������������������͕�������}������͍����������������������������������(����������������ɕЀ􁥹�����ܡ��������}���������ܤ���������������������ɕЀ������������m��m��t������������������������������������х��́������ɝ����������������������������������������������ф��ݥ���������ѥ镐�Ѽ���(�����������������������(�����������������������ѥ�Ք쀼��ݥѠ���������������(�����������������(����������������Y	I}������}�Ʌ�ձ����������}��������ᵥ�m��m��t�����ܰ(������������������������������������������}���m��m��t��������m��m��t��(�����������������������ѡ���������͡������(�������������������(��������������������������Źй�����}͡��������Ĥ���������������������������ѕ}͵�������յ̡��������ͥ�������m��t����ᵥ�m��m��t�����ܤ������������������(����������������ɕЀ􁍽�}��������������Ѡ������}�������������Ѡ��������������������}��������(������������􀀀�������������ȁ�����(��������􀀀�����������������ȁ�Ȁ��((�������������������ݕ������є������Ѽ�������������(�����������(������������������}ͥ��������������񕹙�ɍ�}���}����є�(����������������ݔ���ѕ�ѕ���������ͥ����������ѡ����ȁ������Ё������������������������䁡�ɐ��Ʌ��ͥ锁����а�ͼ�����ݥѠ�͵���������������Ʌ��(���������������(��������������ش�Ʌѕ}�������(����������͔(��������������ش�Ʌѕ}����������������}����ѕ}�����((����������Ȁ�쁕�ش�Ʌѕ}��������������������ѕ}��������ش�Ʌѕ}����ବ����������������������}�������Ʌ��	��m��ش�Ʌѕ}������(�����������������ɕ���������������������������Ʌ��	���������������}�����(���������������}����������(�������������ɕ���(�����������ɕ���}�Ʌѕ�䡝������ᵥ�����������Ѐ���l�����}�������������(����􀀀��������������������ɕ��́����ѕ����(����������������������������������������������((������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍�������������������ѕɅѥ��}����͡}����������Ȱ�������������􀀀�����������������ȁ�����(����􀀀���������������������ȁ�Ȁ��(����I��Ʌ��������������}������(()��ѥ�����Y	I}����ɕ��ɔ�����}��ѕɹ��}����̀������(���������������������1=P���l�l��������%%%}��}Ʌѥ��Ʌѥ�l�l��(����������������1=P���ᵥ�l�l�mM	5at����Ё�Ʌ��	��l�t����Ё������l�l��(������������������Ш����ɕ��)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}����(������Ѐ�����Ȱ����������Ѐ����������}ͥ��������������Ѐ�����ٜ��������������Ѐ������᥵յ}�Ʌ������(����������������}��ɵ�Ф������������ش�Ʌѕ}��������������������ѕ}�����(���������ٽ����I��Ʌ��	������������ٜ��������������ɕ��􁝙��������I��5��((������������Ʌ������������Ʌ��	��������������᥵յ}�Ʌ����������	��m��������������ѕ}�����������������͔������������ش�Ʌѕ}������������������᥵յ}�Ʌ���������Ʌ��	������������ٜ�����������Ʌ��	��l�t�􁵅᥵յ}�Ʌ������������������ɕ��􁝙��������I��5��(�����(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ�������������ٽ������}������������������m�����ٜ���Ȱ���������������������}��������}�����5A}5}5M}1H��������������������ٕ��������}ͥ�����Ȥ��������������������Ȁ�����쁍��ፙ��񍡅�������쀬����������������������������������}�����􀙝����}ͥ����m��m��t�(������������������Źй��ͭ���}��ݕȀ��ܠ�����������Źй��ͭ}����Ѐ����Ĥ�(���������������������������������}�������������������������􁍅��}ᵥ��������Ʌѥ�m��m��t�����}��������ᵥ�m��m��t��(����������������������}ͥ��������(�����������������􁵅����m��m��t���������������������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍��������������������������ᵅ᥵յ}�Ʌ���������������������������������������m��m��t��􁵅᥵յ}�Ʌ����������������������������m��m��t��􁉥���������������(��������􀀀�����������������ȁ�����(����􀀀���������������������ȁ�Ȁ��(��������������}ͥ��������������������ɕ�������������ɕ�ɸ�������}ͥ�������(()ٽ��)Y	I}����ѕɅѥ��}���������}��ѕɹ��}����̀������������1=P���l�l��(����������������������������1=P�������Ʌѥ�l��������%%%}��}Ʌѥ��Ʌѥ�l�l��)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}��������1=P�����ᵥ�l�l�mM	5at�(����1=P��������l�l���������Ѐ�����Ʌ��	��l�t�������Ѐ�������}����������Ѐ����������l�l��������Ѐ���������Ȱ�������}ͥ���������������%%%}ͥ��}����}Ѐ��������ͥ���􀙝����}ͥ���(���������1=P�������}��ᵥ��l�mM	5at�􀡍����1=P����l�mM	5at���ᵥ�����������1=P�������}���ܥl�l���􀡍����1=P����l�l�������(�����������Ѐ������}�������l��􀡍������Ѐ���l�������������(�����ٽ����������Ʌѥ�쀼����Ё������((�������͕С���ܰ����ͥ镽�����ܤ��(����������}ͥ�������	I}����ɕ��ɔ����������Ʌѥ�����ᵥ����Ʌ��	������������������(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍����������������������������������}�����􀙰�ͥ�������m��t�(�����������������������������͕�������}������͍������������������������������(���������������������������ܡ��������}������������m��t��������������������������m��m��t��쀼��ͥ���Ё�Ʌ�ձ������́���������(���������������������􀀀�����������������ȁ�����(����􀀀���������������������ȁ�Ȁ��((�����������ѥ锁�Ʌ�ձ�́ݥѠ���ݕ�����������յ��ȁ������(�������((�������}�����	I}������}�Ʌ������������}���ܰ�����}��ᵥ�������}��������(����������������}��ɵ�Ф������������Ѐ���������(�������������������ݕ������є������Ѽ�������������(�����������(������������������}ͥ��������������񕹙�ɍ�}���}����є�������������������ݔ���ѕ�ѕ���������ͥ����������ѡ����ȁ������Ё������������������������䁡�ɐ��Ʌ��ͥ锁����а�ͼ�����ݥѠ�͵���������������Ʌ��(���������������(�����������������������������������͔����������������􁍙��������}����ѕ}�����(���������(����������Ȁ�쁤�ፙ������������ѕ}�������������������������������}�������Ʌ��	��m�t��(�����������������ɕ��������������������������ፙ������������ѕ}����ँ���������������􁍙������������ѕ}�����(�������������������������������������������Ȁ���􁍙������������ѕ}����������������������������������Ё�����չ��������	��m�t������}������������������������չ�����������(���������������������ɕ������������������������������ش�Ʌѕ}���������������������������͔����������������ش�Ʌѕ}����������������������������͔�������(����������ѥ����Ё����������������Ѐ��������􁝕�Ʌ��ͥ����̡��������}���������������Ѐ��������􁝕�Ʌ��ͥ����̡�����5a}	%QM}AI}I9U1�������񵽑�}�Ȥ�����������������ᙙ��(����������������􁙙�����������ɥ�ј��������������̀�����͐����̀��������͐������������������������������(����������ش�Ʌѕ}������������������������}�������Ʌ��	��m��ش�Ʌѕ}����������������������є�I�͕���ɔ����̀��(����������Ѐ��������}������ձ��Ʌ���������������ձ��Ʌ���������Ʌ��	���������������}���������������������}�������ձ��Ʌ�����������������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ������������������Ȁ�����쁍��ፙ��񍡅�������쁍�������������������������������������������}�����􀙰�ͥ�������m��t�����������������I�����С��������}������������������������������������I��Ʌ��������������}����������������͔�������������M!=U1�9=P�!AA8�%9QI90�II=H(�����������(��������II=I�������%9QI90�II=H�%8�Y	H�9\�=������͔�͕����՜�ɕ���q����������������Ĥ�������(((((���������������������������������������������������������������������(��(��������}хɝ�������(��(��������ձ�ѕ́хɝ�Ё������ȁ	H���������(��(�����Ѐ�����Լ�(��(����������������������������������������������������������������������()��ѥ��ٽ��)����}хɝ����������}��ѕɹ��}����̀������(����������������������1=P���l�l��(�����������������1=P������������Ʌѥ�l��(�������������������Ёхɝ}���l�l�����Ѐ�������}ͥ�����}�������Ѐ�����Ʌ��}����)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}��������%%%}ͥ��}����}Ё�������������ͥ���􀙝����}ͥ�������1=P���ɕ����ѽ�(������Ѐ�����Ȱ�����ѽщ��������}����������Ѐ�����Ʌ��ͥ销���������񵽑�}��((������ش�Ʌѕ}��������������������ѕ}�����(���������Ʌ��}�������Ʌ��	���������������}�����(������ش�Ʌѕ}�������(��������}����􁝕љɅ�������������������������}�������(�����������}ͥ�����}����􁵕��}�����������񵽑�}�Ȁ������񍡅���������(��������}����􁍙������ٝ}����ѕ}���̀���Ʌ��ͥ销��������������������Źй�����}͡��������Ĥ(������������}���������(��������}�����􁍙��������Ʌѕ}�����������}�����􁍙����������}�������(��������}�����􀡍���񵽑�}�Ȁ������񍡅���������(������(�������ɕ����ѽȁ�́ѡ����ɍ��х������ѡ��хɝ�Ё����є�ѡ�Ё͡�ձ�(������������������ٕɅ�����ѡ��ɕ�������������ɔ�������Ѽ�ѡ�(�����������͕���ȁ����������ȁ������ձЁѼ���������Ʌ��̸((�������M�����ݔ��ɔ���������ѡ���ٕɅ�������є��ݔ�͡�ձ��������������ɕ����ѽȀ����ѡ����䈰����ɕ�ͥ����Ё���ѡ���ٕɅ�������є(��������́�ɕ�ѕȁѡ���ѡ��ɕ����������є���������ɕ�ͥ�������������ѡ���͔���I��ͽ������Ʌ���́�ɔ��ɽ������ĸ�((�������U�ѥ��ݔ���Ёѡ�����ٔ����������ݽɭ�����ݔ����ѡ�������ݥ��(������������������������ɕ�����Ʌѥ�����ɕ����ѽ��������ԸԀ���٭��̤���������ĸ�����������������ȁ����͕�����������������ᭉ�̤�����������������ܔ��������ȁɕ͕����(�������ݥѠ������ȁ��ѕ����ѥ�����ȁ�ѡ�ȁم�Օ̸((�������(����ɕ����ѽȀ�̀����܀�������������񍽵�ɕ����}Ʌѥ������������ԸԤ���������ɕ����ѽȀ���(��������ɕ����ѽȀ�����������ɕ����ѽȀ�����(��������ɕ����ѽȀ�����(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ѐ�������������������Ȁ�����쁍��ፙ��񍡅�������쁍������������������хɝ}���m��m��t�������ѽȀ������}����(������������������m��m��t�������������������������Ѐ�������}������m��m��t���������ĸ�((�������������������������������������}�����􀙰�ͥ�������m��t�����������������хɝ}���m��m��t�������ѽȀ������}����(�������������������͡��������́�������������Ʉ���������ȁݡ�Ёѡ�������(�����������������������}�����񉱽��}������M!=IQ}QeA������������������������������}����ᵕ��}������Ȥ(���������������������������}����􁵕��}�������(�������������������������������������Ё�������ɕ�͔��������ԩ�ٕɅ�����(�����������������������}����ᵕ��}������̀��Ȥ(�����������������������}����􁵕��}������̀���(������������������͔��������}������(�����������������������}������(����������������хɝ}���m��m��t��􁅑�}���������������������������������хɝ}���m��m��t��a}	%QM}AI}!990�������������������хɝ}���m��m��t��a}	%QM}AI}!990��������������������������������ɝ}���m��m��t���������􀀀�����������������ȁ�����(����������������a}	%QM}AI}I9U1�����������������Ȁ�����쁍��ፙ��񍡅�������쀬����������������������хɝ}���m��m��t���a}	%QM}AI}I9U1�����������������хɝ}���m��m��t���մ���������������������������􀀀���������������������ȁ�Ȁ��((�������������}��������}�����5A}5}5M}1H�(����������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ����������������ɕ�Ս�}ͥ���хɝ}���m����������Ʌѥ�m��������}����������񍡅��������(������������������������5a}	%QM}AI}I9U1�����������(�����������хɝ�Ё���(�������(����ѽщ�����������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ��������������Ȁ�����쁍��ፙ��񍡅�������쁍����������������������хɝ}���m��m��t��a}	%QM}AI}!990�(����������������хɝ}���m��m��t��a}	%QM}AI}!990�������������ѽщ������ɝ}���m��m��t���������������(��������ɕ�������хɝ�Ё�������������(�������(��������ѽщ���ੵ���Ʌ��}�������ѽщ�����������������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ������������������Ȁ�����쁍��ፙ��񍡅�������쁍����������������������хɝ}���m��m��t��􀩵���Ʌ��}��������������������хɝ}���m��m��t����щ�������������������������������((((((���������������������������������������������������������������������(��(����	I}�ѕɅѥ��}������(��(��������������Ʌ���ݥѠ�����ͥɕ���ٕɅ�������є(��(�����Ѐ�����Լ�(��(����������������������������������������������������������������������()ٽ��)	I}�ѕɅѥ��}���������}��ѕɹ��}����̀������������1=P���l�l��(������������������������1=P�������Ʌѥ�l��������%%%}��}Ʌѥ��Ʌѥ�l�l��)�����M����������}Ё���������������􀙝���񍙜�������I����Ѐ��������؀􀙝����}��������1=P�����ᵥ�mM	5at�����1=P����������������Ѐ����хɝ}���l�l��������Ѐ��������}���������Ʌ��}����������Ѐ���������Ȱ��ѡ}�ٕ�(������Ѐ����������}ͥ�����}�������������������}���������%%%}ͥ��}����}Ѐ��������ͥ���􀙝����}ͥ���(��������}������(��������}хɝ���������������������Ʌѥ���хɝ}������������}ͥ�����}����������Ʌ��}�����(����������������Ʌ�ձ���������(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ����(�����������������}��������}�����5A}5}5M}1H��������������������ٕ��������}ͥ�����Ȥ��������������������Ȁ�����쁍��ፙ��񍡅�������쁍������������������1=P�������а���ͭ���}��ݕ�������������������}�����􀙰�ͥ�������m��t�(�������������������}�����񉱽��}������!=IQ}QeA��쀼��9=I4��MQIP��ȁMQ=@�������(�����������������������Ѐ�����ĭ���̸Ե��m��m��t��������������(��������������������Ѐ��������������������ͭ���}��ݕ����􁝙����Źй��ͭ}����Ѐ�������(���������������������������͔�������������������������Ѐ�����ĭ���̸Ե��m��m��t����������쀨�(��������������������Ѐ��������������������ͭ���}��ݕ����􁝙����Źй��ͭ}�����͡����������(�������������������������������Źй��ͭ���}��ݕȀ��ܠ�������ͭ���}��ݕ��������Ĥ�((�������������������}������͍��������������܁��Ё���ѥ���镐����������������(���������������(���������������������������������}�����������������������������ܡ��������}���������ܤ����������������������������х��́���ɝ���ݥ�����ٔ�Ѽ�������(������������������������ձ�є�ѡ����ͭ���������ѥ���������������������������ͽ�����������ѥ����������������(�������������������(�����������������ѡ}�ٕȀ􁍅��}ᵥ��������Ʌѥ�m��m��t�����}��������ᵥ����������������������������ѡ}�ٕȤ�����������ͥ��������(��������������������хɝ}���m��m��t�􁅹����}ͥ�����}����(�����������������ٽ���������������������}��������ᵥ������ܰ�����хɝ}���m��m��t����������������������������ѕɅѥ��}����͡}����������Ȱ�������������􀀀��������������������(����􀀀��������������������Ȁ��((�������������������є�ݡ��������ɕ�����ѡ��ɕ͕ٽ�ȁѼ���ͥѥٔ�ͥ锸(�������(������Ȁ���ش�Ʌѕ}����������������}����ѕ}�����(�����������ش�Ʌѕ}�����􁍙������������ѕ}��������ش�Ʌѕ}����ବ���������������I��Ʌ��	���������������}���������(�������������ɕ�������������������ش�Ʌѕ}�����􁍙������������ѕ}�����((����I��Ʌ��������������}������((((((�������������������������������������������������������������������������(��(��������	I}�ѕɅѥ��}������(��(��������Ƚ��є�(��(����������́�����Ʌ������5@́��ф�ݥѠ�������Ё����є(��(��������������������������������������������������������������������������()ٽ��)	I}�ѕɅѥ��}���������}��ѕɹ��}����̀������������1=P���l�l��(������������������������1=P�������Ʌѥ�l��������%%%}��}Ʌѥ��Ʌѥ�l�l��)�����M����������}Ё���������������􀙝���񍙜�����1=P�����ᵥ�mM	5at�����1=P����������������Ѐ����хɝ}���l��������Ѐ��������}������������������Ѐ�����Ȱ��������%%%}ͥ��}����}Ѐ��������ͥ���􀙝����}ͥ������������������}�����(�����ٽ����I��Ʌ��	���������������}�����(����������ѥ锄���(������Ȁ��Ȁ�쁝Ȁፙ��񵽑�}����Ȭ����(����������������ձ�є�����������(�����������(���������������􁽹}������������хɝ}���������}������Ȱ��Ȥ�(�����������������}��������}�����5A}5}5M}1H��������������������ٕ��������}ͥ�����Ȥ�������������ɕ�Ս�}ͥ���хɝ}�����������Ʌѥ�m��������}����������������������(����������Ȁ�����쁍��ፙ��񍡅�������쁍������������������1=P�������а���ͭ���}��ݕ�������������������}�����􀙰�ͥ�������m��t�(�������������������}�����񉱽��}������!=IQ}QeA��쀼��9=I4��MQIP��ȁMQ=@�������(�����������������������Ѐ�����ĭ���̸Ե��m��m��t��������������(��������������������Ѐ��������������������ͭ���}��ݕ����􁝙����Źй��ͭ}����Ѐ�������(���������������������������͔�������������������������Ѐ�����ĭ���̸Ե��m��m��t����������쀨�(��������������������Ѐ��������������������ͭ���}��ݕ����􁝙����Źй��ͭ}�����͡����������(�������������������������������Źй��ͭ���}��ݕȀ��ܠ�������ͭ���}��ݕ��������Ĥ�(�����������������������������͕�������}������͍������������������������������(���������������������������������}�����������������������������ܡ��������}���������ܤ����������������������������х��́���ɝ���ݥ�����ٔ�Ѽ�������(������������������������ձ�є�ѡ����ͭ���������ѥ���������������������������ͽ�����������ѥ����������������(�������������������(�����������������ٽ��������}ᵥ��������Ʌѥ�m��m��t�����}��������ᵥ��������������������ٽ���������������������}��������ᵥ������ܰ�����хɝ}���m��t���������������(�������������ѕɅѥ��}����͡}����������Ȱ�������������������������}��������������Ѡ���5a}	%QM}AI}!990����������������������}��������������Ѡ���хɝ}���m��t����������􀀀�����������������ȁ�����(����􀀀���������������������ȁ�Ȁ��((����I��Ʌ��������������}������(￿