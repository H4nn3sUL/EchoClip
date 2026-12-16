/*
 *	MP3 quantization
 *
 *	Copyright (c) 1999-2000 Mark Taylor
 *	Copyright (c) 2000-2012 Robert Hegemann
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

/* $Id: vbrquantize.c,v 1.142 2012/02/07 13:36:35 robert Exp $ */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif


#include "lame.h"
#include "machine.h"
#include "encoder.h"
#include "util.h"
#include "vbrquantize.h"
#include "quantize_pvt.h"




struct algo_s;
typedef struct algo_s algo_t;

typedef void (*alloc_sf_f) (const algo_t *, const int *, const int *, int);
typedef uint8_t (*find_sf_f) (const FLOAT *, const FLOAT *, FLOAT, unsigned int, uint8_t);

struct algo_s {
    alloc_sf_f alloc;
    find_sf_f  find;
    const FLOAT *xr34orig;
    lame_internal_flags *gfc;
    gr_info *cod_info;
    int     mingain_l;
    int     mingain_s[3];
};



/*  Remarks on optimizing compilers:
 *
 *  the MSVC compiler may get into aliasing problems when accessing
 *  memory through the fi_union. declaring it volatile does the trick here
 *
 *  the calc_sfb_noise_* functions are not inlined because the intel compiler
 *  optimized executeables won't work as expected anymore
 */

#ifdef _MSC_VER
#  if _MSC_VER < 1400
#  define VOLATILE volatile
#  else
#  define VOLATILE
#  endif
#else
#  define VOLATILE
#endif

typedef VOLATILE union {
    float   f;
    int     i;
} fi_union;



#ifdef TAKEHIRO_IEEE754_HACK
#define DOUBLEX double
#else
#define DOUBLEX FLOAT
#endif
 
#define MAGIC_FLOAT_def (65536*(128))
#define MAGIC_INT_def    0x4b000000

#ifdef TAKEHIRO_IEEE754_HACK
#else
/*********************************************************************
 * XRPOW_FTOI is a macro to convert floats to ints.
 * if XRPOW_FTOI(x) = nearest_int(x), then QUANTFAC(x)=adj43asm[x]
 *                                         ROUNDFAC= -0.0946
 *
 * if XRPOW_FTOI(x) = floor(x), then QUANTFAC(x)=asj43[x]
 *                                   ROUNDFAC=0.4054
 *********************************************************************/
#  define QUANTFAC(rx)  adj43[rx]
#  define ROUNDFAC_def 0.4054f
#  define XRPOW_FTOI(src,dest) ((dest) = (int)(src))
#endif

static int const MAGIC_INT = MAGIC_INT_def;
#ifndef TAKEHIRO_IEEE754_HACK
static DOUBLEX const ROUNDFAC = ROUNDFAC_def;
#endif
static DOUBLEX const MAGIC_FLOAT = MAGIC_FLOAT_def;


inline static  float
vec_max_c(const float * xr34, unsigned int bw)
{
    float   xfsf = 0;
    unsigned int i = bw >> 2u;
    unsigned int const remaining = (bw & 0x03u);

    while (i-- > 0) {
        if (xfsf < xr34[0]) {
            xfsf = xr34[0];
        }
        if (xfsf < xr34[1]) {
            xfsf = xr34[1];
        }
        if (xfsf < xr34[2]) {
            xfsf = xr34[2];
        }
        if (xfsf < xr34[3]) {
            xfsf = xr34[3];
        }
        xr34 += 4;
    }
    switch( remaining ) {
    case 3: if (xfsf < xr34[2]) xfsf = xr34[2];
    case 2: if (xfsf < xr34[1]) xfsf = xr34[1];
    case 1: if (xfsf < xr34[0]) xfsf = xr34[0];
    default: break;
    }
    return xfsf;
}


inline static  uint8_t
find_lowest_scalefac(const FLOAT xr34)
{
    uint8_t sf_ok = 255;
    uint8_t sf = 128, delsf = 64;
    uint8_t i;
    FLOAT const ixmax_val = IXMAX_VAL;
    for (i = 0; i < 8; ++i) {
        FLOAT const xfsf = ipow20[sf] * xr34;
        if (xfsf <= ixmax_val) {
            sf_ok = sf;
            sf -= delsf;
        }
        else {
            sf += delsf;
        }
        delsf >>= 1;
    }
    return sf_ok;
}


inline static void
k_34_4(DOUBLEX x[4], int l3[4])
{
#ifdef TAKEHIRO_IEEE754_HACK
    fi_union fi[4];

    assert(x[0] <= IXMAX_VAL && x[1] <= IXMAX_VAL && x[2] <= IXMAX_VAL && x[3] <= IXMAX_VAL);
    x[0] += MAGIC_FLOAT;
    fi[0].f = x[0];
    x[1] += MAGIC_FLOAT;
    fi[1].f = x[1];
    x[2] += MAGIC_FLOAT;
    fi[2].f = x[2];
    x[3] += MAGIC_FLOAT;
    fi[3].f = x[3];
    fi[0].f = x[0] + adj43asm[fi[0].i - MAGIC_INT];
    fi[1].f = x[1] + adj43asm[fi[1].i - MAGIC_INT];
    fi[2].f = x[2] + adj43asm[fi[2].i - MAGIC_INT];
    fi[3].f = x[3] + adj43asm[fi[3].i - MAGIC_INT];
    l3[0] = fi[0].i - MAGIC_INT;
    l3[1] = fi[1].i - MAGIC_INT;
    l3[2] = fi[2].i - MAGIC_INT;
    l3[3] = fi[3].i - MAGIC_INT;
#else
    assert(x[0] <= IXMAX_VAL && x[1] <= IXMAX_VAL && x[2] <= IXMAX_VAL && x[3] <= IXMAX_VAL);
    XRPOW_FTOI(x[0], l3[0]);
    XRPOW_FTOI(x[1], l3[1]);
    XRPOW_FTOI(x[2], l3[2]);
    XRPOW_FTOI(x[3], l3[3]);
    x[0] += QUANTFAC(l3[0]);
    x[1] += QUANTFAC(l3[1]);
    x[2] += QUANTFAC(l3[2]);
    x[3] += QUANTFAC(l3[3]);
    XRPOW_FTOI(x[0], l3[0]);
    XRPOW_FTOI(x[1], l3[1]);
    XRPOW_FTOI(x[2], l3[2]);
    XRPOW_FTOI(x[3], l3[3]);
#endif
}





/*  do call the calc_sfb_noise_* functions only with sf values
 *  for which holds: sfpow34*xr34 <= IXMAX_VAL
 */

static  FLOAT
calc_sfb_noise_x34(const FLOAT * xr, const FLOAT * xr34, unsigned int bw, uint8_t sf)
{
    DOUBLEX x[4];
    int     l3[4];
    const FLOAT sfpow = pow20[sf + Q_MAX2]; /*pow(2.0,sf/4.0); */
    const FLOAT sfpow34 = ipow20[sf]; /*pow(sfpow,-3.0/4.0); */

    FLOAT   xfsf = 0;
    unsigned int i = bw >> 2u;
    unsigned int const remaining = (bw & 0x03u);

    while (i-- > 0) {
        x[0] = sfpow34 * xr34[0];
        x[1] = sfpow34 * xr34[1];
        x[2] = sfpow34 * xr34[2];
        x[3] = sfpow34 * xr34[3];

        k_34_4(x, l3);

        x[0] = fabsf(xr[0]) - sfpow * pow43[l3[0]];
        x[1] = fabsf(xr[1]) - sfpow * pow43[l3[1]];
        x[2] = fabsf(xr[2]) - sfpow * pow43[l3[2]];
        x[3] = fabsf(xr[3]) - sfpow * pow43[l3[3]];
        xfsf += (x[0] * x[0] + x[1] * x[1]) + (x[2] * x[2] + x[3] * x[3]);

        xr += 4;
        xr34 += 4;
    }
    if (remaining) {
        x[0] = x[1] = x[2] = x[3] = 0;
        switch( remaining ) {
        case 3: x[2] = sfpow34 * xr34[2];
        case 2: x[1] = sfpow34 * xr34[1];
        case 1: x[0] = sfpow34 * xr34[0];
        }

        k_34_4(x, l3);
        x[0] = x[1] = x[2] = x[3] = 0;

        switch( remaining ) {
        case 3: x[2] = fabsf(xr[2]) - sfpow * pow43[l3[2]];
        case 2: x[1] = fabsf(xr[1]) - sfpow * pow43[l3[1]];
        case 1: x[0] = fabsf(xr[0]) - sfpow * pow43[l3[0]];
        }
        xfsf += (x[0] * x[0] + x[1] * x[1]) + (x[2] * x[2] + x[3] * x[3]);
    }
    return xfsf;
}



struct calc_noise_cache {
    int     valid;
    FLOAT   value;
};

typedef struct calc_noise_cache calc_noise_cache_t;


static  uint8_t
tri_calc_sfb_noise_x34(const FLOAT * xr, const FLOAT * xr34, FLOAT l3_xmin, unsigned int bw,
                       uint8_t sf, calc_noise_cache_t * did_it)
{
    if (did_it[sf].valid == 0) {
        did_it[sf].valid = 1;
        did_it[sf].value = calc_sfb_noise_x34(xr, xr34, bw, sf);
    }
    if (l3_xmin < did_it[sf].value) {
        return 1;
    }
    if (sf < 255) {
        uint8_t const sf_x = sf + 1;
        if (did_it[sf_x].valid == 0) {
            did_it[sf_x].valid = 1;
            did_it[sf_x].value = calc_sfb_noise_x34(xr, xr34, bw, sf_x);
        }
        if (l3_xmin < did_it[sf_x].value) {
            return 1;
        }
    }
    if (sf > 0) {
        uint8_t const sf_x = sf - 1;
        if (did_it[sf_x].valid == 0) {
            did_it[sf_x].valid = 1;
            did_it[sf_x].value = calc_sfb_noise_x34(xr, xr34, bw, sf_x);
        }
        if (l3_xmin < did_it[sf_x].value) {
            return 1;
        }
    }
    return 0;
}


/**
 *  Robert Hegemann 2001-05-01
 *  calculates quantization step size determined by allowed masking
 */
static int
calc_scalefac(FLOAT l3_xmin, int bw)
{
    FLOAT const c = 5.799142446; /* 10 * 10^(2/3) * log10(4/3) */
    return 210 + (int) (c * log10f(l3_xmin / bw) - .5f);
}

static uint8_t
guess_scalefac_x34(const FLOAT * xr, const FLOAT * xr34, FLOAT l3_xmin, unsigned int bw, uint8_t sf_min)
{
    int const guess = calc_scalefac(l3_xmin, bw);
    if (guess < sf_min) return sf_min;
    if (guess >= 255) return 255;
    (void) xr;
    (void) xr34;
    return guess;
}


/* the find_scalefac* routines calculate
 * a quantization step size which would
 * introduce as much noise as is allowed.
 * The larger the step size the more
 * quantization noise we'll get. The
 * scalefactors are there to lower the
 * global step size, allowing limited
 * differences in quantization step sizes
 * per band (shaping the noise).
 */

static  uint8_t
find_scalefac_x34(const FLOAT * xr, const FLOAT * xr34, FLOAT l3_xmin, unsigned int bw,
                  uint8_t sf_min)
{
    calc_noise_cache_t did_it[256];
    uint8_t sf = 128, sf_ok = 255, delsf = 128, seen_good_one = 0, i;
    memset(did_it, 0, sizeof(did_it));
    for (i = 0; i < 8; ++i) {
        delsf >>= 1;
        if (sf <= sf_min) {
            sf += delsf;
        }
        else {
            uint8_t const bad = tri_calc_sfb_noise_x34(xr, xr34, l3_xmin, bw, sf, did_it);
            if (bad) {  /* distortion.  try a smaller scalefactor */
                sf -= delsf;
            }
            else {
                sf_ok = sf;
                sf += delsf;
                seen_good_one = 1;
            }
        }
    }
    /*  returning a scalefac without distortion, if possible
     */
    if (seen_good_one > 0) {
        sf = sf_ok;
    }
    if (sf <= sf_min) {
        sf = sf_min;
    }
    return sf;
}



/***********************************************************************
 *
 *      calc_short_block_vbr_sf()
 *      calc_long_block_vbr_sf()
 *
 *  Mark Taylor 2000-??-??
 *  Robert Hegemann 2000-10-25 made functions of it
 *
 ***********************************************************************/

/* a variation for vbr-mtrh */
static int
block_sf(algo_t * that, const FLOAT l3_xmin[SFBMAX], int vbrsf[SFBMAX], int vbrsfmin[SFBMAX])
{
    FLOAT   max_xr34;
    const FLOAT *const xr = &that->cod_info->xr[0];
    const FLOAT *const xr34_orig = &that->xr34orig[0];
    const int *const width = &that->cod_info->width[0];
    const char *const energy_above_cutoff = &that->cod_info->energy_above_cutoff[0];
    unsigned int const max_nonzero_coeff = (unsigned int) that->cod_info->max_nonzero_coeff;
    uint8_t maxsf = 0;
    int     sfb = 0, m_o = -1;
    unsigned int j = 0, i = 0;
    int const psymax = that->cod_info->psymax;

    assert(that->cod_info->max_nonzero_coeff >= 0);

    that->mingain_l = 0;
    that->mingain_s[0] = 0;
    that->mingain_s[1] = 0;
    that->mingain_s[2] = 0;
    while (j <= max_nonzero_coeff) {
        unsigned int const w = (unsigned int) width[sfb];
        unsigned int const m = (unsigned int) (max_nonzero_coeff - j + 1);
        unsigned int l = w;
        uint8_t m1, m2;
        if (l > m) {
            l = m;
        }
        max_xr34 = vec_max_c(&xr34_orig[j], l);

        m1 = find_lowest_scalefac(max_xr34);
        vbrsfmin[sfb] = m1;
        if (that->mingain_l < m1) {
            that->mingain_l = m1;
        }
        if (that->mingain_s[i] < m1) {
            that->mingain_s[i] = m1;
        }
        if (++i > 2) {
            i = 0;
        }
        if (sfb < psymax && w > 2) { /* mpeg2.5 at 8 kHz doesn't use all scalefactors, unused have width 2 */
            if (energy_above_cutoff[sfb]) {
                m2 = that->find(&xr[j], &xr34_orig[j], l3_xmin[sfb], l, m1);
#if 0
                if (0) {
                    /** Robert Hegemann 2007-09-29:
                     *  It seems here is some more potential for speed improvements.
                     *  Current find method does 11-18 quantization calculations.
                     *  Using a "good guess" may help to reduce this amount.
                     */
                    uint8_t guess = calc_scalefac(l3_xmin[sfb], l);
                    DEBUGF(that->gfc, "sfb=%3d guess=%3d found=%3d diff=%3d\n", sfb, guess, m2,
                           m2 - guess);
                }
#endif
                if (maxsf < m2) {
                    maxsf = m2;
                }
                if (m_o < m2 && m2 < 255) {
                    m_o = m2;
                }
            }
            else {
                m2 = 255;
                maxsf = 255;
            }
        }
        else {
            if (maxsf < m1) {
                maxsf = m1;
            }
            m2 = maxsf;
        }
        vbrsf[sfb] = m2;
        ++sfb;
        j += w;        
    }
    for (; sfb < SFBMAX; ++sfb) {
        vbrsf[sfb] = maxsf;
        vbrsfmin[sfb] = 0;
    }
    if (m_o > -1) {
        maxsf = m_o;
        for (sfb = 0; sfb < SFBMAX; ++sfb) {
            if (vbrsf[sfb] == 255) {
                vbrsf[sfb] = m_o;
            }
        }
    }
    return maxsf;
}



/***********************************************************************
 *
 *  quantize xr34 based on scalefactors
 *
 *  block_xr34
 *
 *  Mark Taylor 2000-??-??
 *  Robert Hegemann 2000-10-20 made functions of them
 *
 ***********************************************************************/

static void
quantize_x34(const algo_t * that)
{
    DOUBLEX x[4];
    const FLOAT *xr34_orig = that->xr34orig;
    gr_info *const cod_info = that->cod_info;
    int const ifqstep = (cod_info->scalefac_scale == 0) ? 2 : 4;
    int    *l3 = cod_info->l3_enc;
    unsigned int j = 0, sfb = 0;
    unsigned int const max_nonzero_coeff = (unsigned int) cod_info->max_nonzero_coeff;

    assert(cod_info->max_nonzero_coeff >= 0);
    assert(cod_info->max_nonzero_coeff < 576);

    while (j <= max_nonzero_coeff) {
        int const s =
            (cod_info->scalefac[sfb] + (cod_info->preflag ? pretab[sfb] : 0)) * ifqstep
            + cod_info->subblock_gain[cod_info->window[sfb]] * 8;
        uint8_t const sfac = (uint8_t) (cod_info->global_gain - s);
        FLOAT const sfpow34 = ipow20[sfac];
        unsigned int const w = (unsigned int) cod_info->width[sfb];
        unsigned int const m = (unsigned int) (max_nonzero_coeff - j + 1);
        unsigned int i, remaining;

        assert((cod_info->global_gain - s) >= 0);
        assert(cod_info->width[sfb] >= 0);
        j += w;
        ++sfb;
        
        i = (w <= m) ? w : m;
        remaining = (i & 0x03u);
        i >>= 2u;

        while (i-- > 0) {
            x[0] = sfpow34 * xr34_orig[0];
            x[1] = sfpow34 * xr34_orig[1];
            x[2] = sfpow34 * xr34_orig[2];
            x[3] = sfpow34 * xr34_orig[3];

            k_34_4(x, l3);

            l3 += 4;
            xr34_orig += 4;
        }
        if (remaining) {
            int tmp_l3[4];
            x[0] = x[1] = x[2] = x[3] = 0;
            switch( remaining ) {
            case 3: x[2] = sfpow34 * xr34_orig[2];
            case 2: x[1] = sfpow34 * xr34_orig[1];
            case 1: x[0] = sfpow34 * xr34_orig[0];
            }

            k_34_4(x, tmp_l3);

            switch( remaining ) {
            case 3: l3[2] = tmp_l3[2];
            case 2: l3[1] = tmp_l3[1];
            case 1: l3[0] = tmp_l3[0];
            }

            l3 += remaining;
            xr34_orig += remaining;
        }
    }
}



static const uint8_t max_range_short[SBMAX_s * 3] = {
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    0, 0, 0
};

static const uint8_t max_range_long[SBMAX_l] = {
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 0
};

static const uint8_t max_range_long_lsf_pretab[SBMAX_l] = {
    7, 7, 7, 7, 7, 7, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};



/*
    sfb=0..5  scalefac < 16
    sfb>5     scalefac < 8

    ifqstep = ( cod_info->scalefac_scale == 0 ) ? 2 : 4;
    ol_sf =  (cod_info->global_gain-210.0);
    ol_sf -= 8*cod_info->subblock_gain[i];
    ol_sf -= ifqstep*scalefac[gr][ch].s[sfb][i];
*/

static void
set_subblock_gain(gr_info * cod_info, const int mingain_s[3], int sf[])
{
    const int maxrange1 = 15, maxrange2 = 7;
    const int ifqstepShift = (cod_info->scalefac_scale == 0) ? 1 : 2;
    int    *const sbg = cod_info->subblock_gain;
    unsigned int const psymax = (unsigned int) cod_info->psymax;
    unsigned int psydiv = 18;
    int     sbg0, sbg1, sbg2;
    unsigned int sfb, i;
    int     min_sbg = 7;

    if (psydiv > psymax) {
        psydiv = psymax;
    }
    for (i = 0; i < 3; ++i) {
        int     maxsf1 = 0, maxsf2 = 0, minsf = 1000;
        /* see if we should use subblock gain */
        for (sfb = i; sfb < psydiv; sfb += 3) { /* part 1 */
            int const v = -sf[sfb];
            if (maxsf1 < v) {
                maxsf1 = v;
            }
            if (minsf > v) {
                minsf = v;
            }
        }
        for (; sfb < SFBMAX; sfb += 3) { /* part 2 */
            int const v = -sf[sfb];
            if (maxsf2 < v) {
                maxsf2 = v;
            }
            if (minsf > v) {
                minsf = v;
            }
        }

        /* boost subblock gain as little as possible so we can
         * reach maxsf1 with scalefactors
         * 8*sbg >= maxsf1
         */
        {
            int const m1 = maxsf1 - (maxrange1 << ifqstepShift);
            int const m2 = maxsf2 - (maxrange2 << ifqstepShift);

            maxsf1 = Max(m1, m2);
        }
        if (minsf > 0) {
            sbg[i] = minsf >> 3;
        }
        else {
            sbg[i] = 0;
        }
        if (maxsf1 > 0) {
            int const m1 = sbg[i];
            int const m2 = (maxsf1 + 7) >> 3;
            sbg[i] = Max(m1, m2);
        }
        if (sbg[i] > 0 && mingain_s[i] > (cod_info->global_gain - sbg[i] * 8)) {
            sbg[i] = (cod_info->global_gain - mingain_s[i]) >> 3;
        }
        if (sbg[i] > 7) {
            sbg[i] = 7;
        }
        if (min_sbg > sbg[i]) {
            min_sbg = sbg[i];
        }
    }
    sbg0 = sbg[0] * 8;
    sbg1 = sbg[1] * 8;
    sbg2 = sbg[2] * 8;
    for (sfb = 0; sfb < SFBMAX; sfb += 3) {
        sf[sfb + 0] += sbg0;
        sf[sfb + 1] += sbg1;
        sf[sfb + 2] += sbg2;
    }
    if (min_sbg > 0) {
        for (i = 0; i < 3; ++i) {
            sbg[i] -= min_sbg;
        }
        cod_info->global_gain -= min_sbg * 8;
    }
}



/*
	  ifqstep = ( cod_info->scalefac_scale == 0 ) ? 2 : 4;
	  ol_sf =  (cod_info->global_gain-210.0);
	  ol_sf -= ifqstep*scalefac[gr][ch].l[sfb];
	  if (cod_info->preflag && sfb>=11)
	  ol_sf -= ifqstep*pretab[sfb];
*/
static void
set_scalefacs(gr_info * cod_info, const int *vbrsfmin, int sf[], const uint8_t * max_range)
{
    const int ifqstep = (cod_info->scalefac_scale == 0) ? 2 : 4;
    const int ifqstepShift = (cod_info->scalefac_scale == 0) ? 1 : 2;
    int    *const scalefac = cod_info->scalefac;
    int const sfbmax = cod_info->sfbmax;
    int     sfb;
    int const *const sbg = cod_info->subblock_gain;
    int const *const window = cod_info->window;
    int const preflag = cod_info->preflag;

    if (preflag) {
        for (sfb = 11; sfb < sfbmax; ++sfb) {
            sf[sfb] += pretab[sfb] * ifqstep;
        }
    }
    for (sfb = 0; sfb < sfbmax; ++sfb) {
        int const gain = cod_info->global_gain - (sbg[window[sfb]] * 8)
            - ((preflag ? pretab[sfb] : 0) * ifqstep);

        if (sf[sfb] < 0) {
            int const m = gain - vbrsfmin[sfb];
            /* ifqstep*scalefac >= -sf[sfb], so round UP */
            scalefac[sfb] = (ifqstep - 1 - sf[sfb]) >> ifqstepShift;

            if (scalefac[sfb] > max_range[sfb]) {
                scalefac[sfb] = max_range[sfb];
            }
            if (scalefac[sfb] > 0 && (scalefac[sfb] << ifqstepShift) > m) {
                scalefac[sfb] = m >> ifqstepShift;
            }
        }
        else {
            scalefac[sfb] = 0;
        }
    }
    for (; sfb < SFBMAX; ++sfb) {
        scalefac[sfb] = 0; /* sfb21 */
    }
}


#ifndef NDEBUG
static int
checkScalefactor(const gr_info * cod_info, const int vbrsfmin[SFBMAX])
{
    int const ifqstep = cod_info->scalefac_scale == 0 ? 2 : 4;
    int     sfb;
    for (sfb = 0; sfb < cod_info->psymax; ++sfb) {
        const int s =
            ((cod_info->scalefac[sfb] +
              (cod_info->preflag ? pretab[sfb] : 0)) * ifqstep) +
            cod_info->subblock_gain[cod_info->window[sfb]] * 8;

        if ((cod_info->global_gain - s) < vbrsfmin[sfb]) {
            /*
               fprintf( stdout, "sf %d\n", sfb );
               fprintf( stdout, "min %d\n", vbrsfmin[sfb] );
               fprintf( stdout, "ggain %d\n", cod_info->global_gain );
               fprintf( stdout, "scalefac %d\n", cod_info->scalefac[sfb] );
               fprintf( stdout, "pretab %d\n", (cod_info->preflag ? pretab[sfb] : 0) );
               fprintf( stdout, "scale %d\n", (cod_info->scalefac_scale + 1) );
               fprintf( stdout, "subgain %d\n", cod_info->subblock_gain[cod_info->window[sfb]] * 8 );
               fflush( stdout );
               exit(-1);
             */
            return 0;
        }
    }
    return 1;
}
#endif


/******************************************************************
 *
 *  short block scalefacs
 *
 ******************************************************************/

static void
short_block_constrain(const algo_t * that, const int vbrsf[SFBMAX],
                      const int vbrsfmin[SFBMAX], int vbrmax)
{
    gr_info *const cod_info = that->cod_info;
    lame_internal_flags const *const gfc = that->gfc;
    SessionConfig_t const *const cfg = &gfc->cfg;
    int const maxminsfb = that->mingain_l;
    int     mover, maxover0 = 0, maxover1 = 0, delta = 0;
    int     v, v0, v1;
    int     sfb;
    int const psymax = cod_info->psymax;

    for (sfb = 0; sfb < psymax; ++sfb) {
        assert(vbrsf[sfb] >= vbrsfmin[sfb]);
        v = vbrmax - vbrsf[sfb];
        if (delta < v) {
            delta = v;
        }
        v0 = v - (4 * 14 + 2 * max_range_short[sfb]);
        v1 = v - (4 * 14 + 4 * max_range_short[sfb]);
        if (maxover0 < v0) {
            maxover0 =������ם�ٴ����������Ё��������������}����������((�������Ʌ�����􁍙��񵽑�}�Ȁ��Ȁ􁵅�Ʌ���}�����聵��Ʌ���}����}�͙}�ɕх��(������������������������������������쀀��������ɕх����(������������쀀��������ɕх����((������Ȁ�͙���������������͙�����������������ى��m͙�t���ى�����m͙�t����������؀��ɵ�4�ى��m͙�t����������������ф��������������������ф��������������������������Ȁ�����Ʌ���}����m͙�t���������������Ѐ�����Ʌ���}����m͙�t����������������Ȁ������Ʌ����m͙�t����ɕх�m͙�t�����������������Ѐ������Ʌ����m͙�t����ɕх�m͙�t��������������������������������������������������������������������������Ĥ����������������������(��������������������������������������������������������������������������������������������������������������������������������������ٴ�����Ĥ������������Ѐ�����������ɵ�4�������������������������ᵅᵥ�͙���������������������􁵅ᵥ�͙���������������������Ȁ�͙���������������͙������������������Ё�������􀡝������ى�����m͙�t����Ȁ���ɕх�m͙�t�����������������������������������������ٴ���������������������ٴ���������������������ɕ��������������������������������������ٴ����Ĥ������������Ѐ�����������ɵ�4�������������������������ᵅᵥ�͙���������������������􁵅ᵥ�͙���������������������Ȁ�͙���������������͙������������������Ё�������􀡝������ى�����m͙�t����Ѐ���ɕх�m͙�t�����������������������������������������ٴ���������������������ɕ��������������������������������������ٴ������������������������􁵅�����������������ٴ�����������������������􁵅���������������������񹽥͕}͡�������������������������􁵅�������������������􁵅����������������ٕȀ�������������������������ٕȀ������ٕȰ��������������ٕȀ������ٕȰ���������(�����������ф�ᵽٕȤ�������������ф�􁵽ٕ�(���������ىɵ�4􁑕�ф���������ىɵ�����ᵥ�͙������������ىɵ�����ᵥ�͙������������������􁵽ٕ�(������������􁵽ٕ�(�����������􁵽ٕ�(������������􁵽ٕ�((�������������������������������}�������������}͍�����������������}������ɕ������������������Ʌ�����􁵅�Ʌ���}����������������͔�����������������������������}�������������}͍�����������������}������ɕ������������������͔����������������������������}�������������}͍�����������������}������ɕ������������������Ʌ�����􁵅�Ʌ���}����������������͔�����������������������������}�������������}͍�����������������}������ɕ������������������͔�����������������쀀�������ѡ�́͡�ձ����Ё���������(������������}�����񝱽���}�������ɵ��(�����������}�����񝱽���}��������������������}�����񝱽���}������������������͔��������}�����񝱽���}���������������������}�����񝱽���}����������������������������Ѐ����͙}ѕ��mM	5at�����������Ȁ�͙��������	5`쀬�͙����������������͙}ѕ��m͙�t�����m͙�t���ىɵ��(�����������������͕�͍������̡���}������ى�������͙}ѕ�������Ʌ�������������������������M�������ѽȡ���}������ى���������(()��ѥ��ٽ��)��э�չС���������}Ѐ��ѡ�Ф)�������Ѐ����Ɍ������}��э�չСѡ�д񝙌��ѡ�д񍽑}������(��������Ɍ���������������ɕ�ɸ��������������ѡ�́͡�ձ����Ё��������Ք�Ѽ�ѡ��݅����͍������ѽ���ɔ�͕���ѕ�����(����II=I�ѡ�д񝙌���%9QI90�II=H�%8�Y	H�9\�=���ؤ������͔�͕����՜�ɕ���q������������Ĥ��(()��ѥ��������ѥ����չ�������������}Ѐ��ѡ�Ф)��������ѥ��Сѡ�Ф�����ѡ�д񍽑}��������������Ѡ�􁹽������չ�����ѡ�д񝙌��ѡ�д񍽑}�������������ɕ�ɸ�ѡ�д񍽑}��������������Ѡ��(((()��ѥ������������Mѕ�ͥ锡���������}Ѐ��ѡ�а��������Ё͙ݽɭmM	5at�(�������������������������Ёى�����mM	5at����Ё���ф�)�����1=P��������������ѡ�д񍽑}������������(������Ѐ����͙ѕ��mM	5at����������������Ѐ����������ىɵ�����������Ȁ����쁤��	5`쀬��������������������ݽɭm�t������ф�������������������������m�t���������������������������m�t�������������������������������������������������������������������������ىɵ����������������������ىɵ�������������������������͙ѕ��m�t�􁝅������������ѡ�д񅱱���ѡ�а�͙ѕ����ى�������ىɵ��(������э�չСѡ�Ф�����������Յ�ѥ����չ����ѡ�Ф�����ѡ�д񍽑}��������������������(����ɕ�ɸ�������(()��ѥ��ٽ��)͕�ɍ������Mѕ�ͥ��ࡍ��������}Ѐ��ѡ�а��������Ё͙ݽɭmM	5at�(�������������������������������Ёى�����mM	5at����Ёхɝ�Ф)��������������������������}��������д񍽑}����������������Ё�����􁍽�}�����񝱽���}�����������Ѐ������Ȁ􁝅���������Ѐ��������}�������������Ѐ����������I}	%QL�������Ѐ������􁝅����Ȁ���(�����������������������ݡ���������Ȥ������������Ȁ􀡰���Ȥ����(��������������������Mѕ�ͥ锡ѡ�а�͙ݽɬ��ى���������Ȁ������������������������������������������}�������������Ѡ����ɝ�Ф��������������Ȁ������(����������������}�������������������������͔����������������������(��������������������}������������������������������}���������������������������������������������}�������������������Ȁ􁝅��}�����������������������Mѕ�ͥ锡ѡ�а�͙ݽɬ��ى���������Ȁ��������������(()��ѥ�����͙��Ѡ��������Ё͙ݽɭmM	5at�)�������Ѐ������������չͥ�������Ё�����������Ȁ����	5`�����쁨��쀴��������������������Ё�������������͙ݽɭm�t���������������ᑤ�����������������􁑤�����������������������͙ݽɭm�t�������������������͙ݽɭm�t����Ԥ������������������������������������Ԥ�����ɕ�ɸ����()��ѥ��ٽ��)����ɥ�������������Ё͙ݽɭmM	5at����Ё͙}��mM	5at����Ё���)�����չͥ�������Ё�����������Ȁ����	5`�����쁨��쀴��������������������Ё�������͙ݽɭm�t���������͙}��m�t����Ѐ��聍��������()��ѥ�������������ɥ�������������Ё͙ݽɭmM	5at����Ё͙}��mM	5at����Ё������Ё�����Ё��)�����չͥ�������Ё�����������Ѐ����ఁ͙�������������������������������Ȁ����	5`�����쁨��쀴������������������������Ё������������͙ݽɭm�t���������������͙ݽɭm�t��������������������������������������������������������������������������������������͔�������������������������Ԥ��������������������������(������������������������������������������͙}��m�t�������������������͙����ँ�����������������͙�����(���������������������������������͔������������Ȁ����	5`�����쁨�����������������������������͙ݽɭm�t�������������͙}��m�t�������������������͙����ँ�����������������͙�����(�������������������������������ɕ�ɸ�͙���)�()��ѥ�����������������}Ё������ѡ�а��������Ё͙ѕ��mM	5at���������Ёى�����mM	5at����Ёىɵ�������1=P��������������ѡ�д񍽑}������������(������Ѐ����������I}	%QL�����ѡ�д񅱱���ѡ�а�͙ѕ����ى�������ىɵ��(������э�չСѡ�Ф�����������Յ�ѥ����չ����ѡ�Ф��������������д񍽑}�������������Ѡ�����ѡ�д񍽑}��������������������(����ɕ�ɸ�������()��ѥ��ٽ��)��=�	��M��ѕ�䡅���}Ё������ѡ�а��������Ё͙ݽɭmM	5at���������Ёى�����mM	5at����Ёхɝ�Ф)�������Ѐ������mM	5at�������Ё������������Ѡ�͙ݽɬ��������Ё����������д񍽑}�����񝱽���}�����������Ѐ���������(�������AIP�Ā��(���������������Ѐ�������􁑴����(����������Ѐ������}���������������Ѐ�����Ԁ������������Ѐ�������􁑴�����������Ȁ�������������������Ё�����͙������������ɥ������͙ݽɬ������������������������������������Q������ѡ�а�����ى�������͙���(�����������������������хɝ�Ф��������������������}���􁉤��������������������􁉤����(���������������������������͔�������������������Ԁ􁉤����(������������������������������Ԁ��������������������������􀡉Ԁ���������(���������������������������͔�������������������ɕ���������������������������������������}�����������������������������􁉥}�����������������������Ё�����͙������������ɥ������͙ݽɬ������������}������������������������������Q������ѡ�а�����ى�������͙���(�������������������������ɕ�ɸ���������������(�������AIP�����(���������������Ѐ������������������(����������Ѐ������}���������������Ѐ�����Ԁ������������Ѐ��������������������Ȁ�������������������Ё�����͙������������ɥ������͙ݽɬ�������������������������������������Q������ѡ�а�����ى�������͙���(�����������������������хɝ�Ф��������������������}���􁉤��������������������􁉤����(���������������������������͔�������������������Ԁ􁉤����(������������������������������Ԁ��������������������������􀡉Ԁ���������(���������������������������͔�������������������ɕ���������������������������������������}�����������������������������􁉥}�����������������������Ё�����͙������������ɥ������͙ݽɬ����������������}���������������������������Q������ѡ�а�����ى�������͙���(�������������������������ɕ�ɸ���������������(�����������������Ѽ������������������������ٕȁ���������(����͕�ɍ������Mѕ�ͥ�����а�����ى�������хɝ�Ф��()��ѥ�����ɕ�Ս�}������������}��ѕɹ��}����̀���������Ё�Ȱ���Ё��(�����(������������������������1=P����ɥ�l���������1=P���ᵥ�mM	5at����Ё��ብ�(������(�����)�����M����������}Ё���������������􀙝���񍙜���������������������}�����􀙝����}ͥ����m��m��t�������������������ȁ͍���������Ʌ��(�������(�������}͍������}��ɔ�������Ȱ�����������}ͥ����(�������������ՙ����}��٥�������ٔ�ͽ�������ѽ�(�������(�������������͕}���}�ՙ�������Ĥ(�����������}�ՙ����}��٥�����������}����������ɕ�ɸ����}��������������Ѡ������}�������������Ѡ��((()���Y	I}������}�Ʌ�������}��ѕɹ��}����̀������������1=P����ɥ�l�l�l���(����������������������1=P���ᵥ�l�l�mM	5at���������Ё������l�l��)�����M����������}Ё���������������􀙝���񍙜�������Ѐ����͙ݽɭ}l�l�mM	5at�������Ѐ����ى�����}l�l�mM	5at���������}Ѐ�ѡ��l�l��������Ё�������Ȁ􁍙��񵽑�}��(������Ё���������􁍙��񍡅��������������Ѐ�����������}��l�l��������������������Ѐ�����������}����������(������Ѐ�����������}�Ȁ��������Ѐ������}����}��l�l����a}	%QM}AI}!990�İ�5a}	%QM}AI}!990��(�����������������������������������a}	%QM}AI}!990�İ�5a}	%QM}AI}!990���(������Ѐ������}����}������5a}	%QM}AI}I9U1�İ�5a}	%QM}AI}I9U1�ā�(������Ѐ������}����}�Ȁ�a}	%QM}AI}I9U1�5a}	%QM}AI}I9U1�������Ѐ�����Ȱ����������Ѐ����������}��((�������͕Ё��ͽ��������������Ʌ��ѕ�(�������(������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ�����������������}�����������������Ȁ�����쁍��ṍ�쀬�������������������������}��m��m��t�􁵅����m��m��t���������������}����}��m��m��t����������������������}������􁵅����m��m��t��������������������}�Ȁ�􁵅����m��m��t�������������ѡ��m��m��t������􀡍������}���������������}͍������}�Ѐ聙���}͍������}��(������������ѡ��m��m��t�����􁝙��������������ѡ��m��m��t����}�����􀙝����}ͥ����m��m��t�������������ѡ��m��m��t����ɥ����ѽɥ�m��m��t�����������������ѡ��m��m��t����}�����񉱽��}������M!=IQ}QeA�������������������ѡ��m��m��t�����������}�����}����Ʌ������������������������������͔������������������ѡ��m��m��t�������􁱽��}�����}����Ʌ������������������������􀀀�����������������ȁ�����(������������͕�ɍ��͍́������ѽ�(�������(������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ������������Ȁ�����쁍��ṍ�쀬����������������������������m��m��t�������������������������}Ѐ�ѡ�Ѐ����m��m��t�������������������Ѐ����͙ݽɬ���ݽɭ}m��m��t�������������������Ѐ����ى�������������}m��m��t�������������������Ѐ����ىɵ��((����������������ىɵ��������}͘�ѡ�а���ᵥ�m��m��t��͙ݽɬ��ى�����������������������ѡ�д񅱱���ѡ�а�͙ݽɬ��ى�������ىɵ��(������������������э�չСѡ�Ф����������������������������͔���������������������������х��́������ɝ������������������������������������������ф��ݥ���������ѥ镐�Ѽ���(�����������������������ѥ�Ք�ݥѠ������������(�������������������(���������������������􀀀�����������������ȁ�����(���������������������́�̜(�������(������}����}�Ȁ��������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ������������}����}�����������������Ȁ�����쁍��ṍ�쀬����������������������}Ё������ѡ�Ѐ����m��m��t�����������������������m��m��t������������������������͕Р�ѡ�д񍽑}������}���l�t�����ͥ镽��ѡ�д񍽑}������}�����������������������ٽ�������ѥ����չ����ѡ�Ф����������������������������͔���������������������������х��́������ɝ������������������������������������������ф��ݥ���������ѥ镐�Ѽ���(�����������������������ѥ�Ք�ݥѠ������������(�������������������(���������������������������}����}��m��m��t����Ս�}��������������Ȱ�������������������}����}�������͕}����}��m��m��t���������􀀀�����������������ȁ�����(����������}����}�Ȁ��͕}����}����������(���������������Ё����Ʌ����������(����������}����}�Ȁ���������}�Ȥ�������������������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ��������������������}����}������a}	%QM}AI}I9U1����������������������٥���ѕ́ѡ������ѡ�Ё�ٕ���Ʌ�ձ����́Ѽ���������ɔ(�����������������������ѡ���5a}	%QM}AI}I9U1(�������������������(������������������������������������������������Ȁ�����쁍��ṍ�쀬����������������������������}����}��m��m��t��a}	%QM}AI}!990��������������������������٥���ѕ́ѡ������ѡ�Ё�ٕ���������́Ѽ���������ɔ(���������������������������ѡ���5a}	%QM}AI}!990(����������������������(�����������������������Q��́�͸�Ё������ѱ�хѕ�����ѡ��%M<����̰����ѡ�(��������������������������������Ѡ���������́����ȁ�����ѡ�Ё����́���������������������������Ѽ�����᥵մ�ͥ锁������������(�����������������������(���������������������������������������������������������������������������������������������ɕ�ɸ���}����}��(������������������(�������=,��ݔ��ɔ������Չ���������ٔ�Ѽ����������܁���䁉����ɔ(�������Ѽ����������ȁ������Ʌ�ձ�(�������(����������������������������}�Ȁ��(����������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ���������������������}���������������������Ȁ�����쁍��ṍ�쀬����������������������������}����}��m��m��t��a}	%QM}AI}!990������������������������������}��m��m��t��a}	%QM}AI}!990������������������������������������͔�����������������������������}��m��m��t��͕}����}��m��m��t�����������������������������������������}������􁵅�����}��m��m��t�������������������������������������}������a}	%QM}AI}I9U1�����������������������Ѐ���l��������������������������������������Ȁ�����쁍��ṍ�쀬�������������������������������������}��m��m��t������������������������������m��t���С����������}��m��m��t���������������������������̀����t��������������������������������������������͔���������������������������m��t�����������������������������������������������������������Ȁ�����쁍��ṍ�쀬������������������������������̀�����������������������������������}��m��m��t��a}	%QM}AI}I9U1����m��t����(�������������������������������������������͔���������������������������������}��m��m��t����������������������������������������������������������������������������������������������������}��m��l�t��͕}����}��m��l�t��������������������������������������}��m��l���􁵅�����}��m��l�t��������������������������������}��m��l����͕}����}��m��l�t������������������������������������}��m��l�t��͕}����}��m��l�t���������������������������������������������������������}��m��l���͕}����}��m��l���������������������������������������}��m��l�t��􁵅�����}��m��l���������������������������������}��m��l�t���͕}����}��m��l�������������������������������������}��m��l���͕}����}��m��l����������������������������������������������������������}��m��l�t��a}	%QM}AI}!990����������������������������������}��m��l�t��a}	%QM}AI}!990�����������������������������������������������������}��m��l���a}	%QM}AI}!990����������������������������������}��m��l���a}	%QM}AI}!990��������������������������������������������������������������}�������������������������Ȁ�����쁍��ṍ�쀬���������������������������������}������􁵅�����}��m��m��t���������������������������������������������}�Ȁ�􁵅�����}����������������������������}�Ȁᵅ�����}�Ȥ�����������������������������������Ѐ���l��������������������������������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ���������������������������������}����������������������������������m�����С�������}������������������������������̀������������������������������������������������͔���������������������������m�������������������������������������������������������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ��������������������������̀�����������������������������������}�����􁵅�����}�Ȁ���m������(�������������������������������������������͔���������������������������������}����������������������������������������������������������������������������Ȁ�������������������������������}���t��͕}����}���t����Ԥ�����������������������������}�����􁵅�����}���t����������������������������}������͕}����}���t�����(���������������������������}���t��͕}����}���t�����(��������������������������������������������}�����͕}����}�������Ԥ�����������������������������}���t��􁵅�����}�������������������������������}���t���͕}����}��������(���������������������������}�����͕}����}��������(�����������������������������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ���������������������������������}������a}	%QM}AI}I9U1����������������������������������}������a}	%QM}AI}I9U1������������������������������������������������������������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ����������������������Ѐ���l��������������������������������������Ȁ�����쁍��ṍ�쀬�������������������������������������}��m��m��t������������������������������m��t���С�������}��m��m��t��������������������������̀����t��������������������������������������������͔���������������������������m��t�����������������������������������������������������������Ȁ�����쁍��ṍ�쀬������������������������������̀�����������������������������������}��m��m��t�􁵅�����}��������m��t����(�������������������������������������������͔���������������������������������}��m��m��t����������������������������������������������������������������������������������������������������}��m��l�t��͕}����}��m��l�t��������������������������������������}��m��l���􁵅�����}��m��l�t��������������������������������}��m��l����͕}����}��m��l�t������������������������������������}��m��l�t��͕}����}��m��l�t���������������������������������������������������������}��m��l���͕}����}��m��l���������������������������������������}��m��l�t��􁵅�����}��m��l���������������������������������}��m��l�t���͕}����}��m��l�������������������������������������}��m��l���͕}����}��m��l�������������������������������������������������Ȁ�����쁍��ṍ�쀬�����������������������������������������}��m��m��t��a}	%QM}AI}!990��������������������������������������}��m��m��t��a}	%QM}AI}!990�������������������������������������������������������������������������������������������������ͅ������������(����������}�Ȁ������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ����������������Ѐ������}�Ȁ����������������Ȁ�����쁍��ṍ�쀬������������������������}�Ȁ�􁵅�����}��m��m��t����������������������������}��m��m��t��a}	%QM}AI}!990������������������������������������������������������������������������}�Ȁ��յ}��(������������������}�Ȁ�a}	%QM}AI}I9U1������������������������������������������������������������}�Ȁᵅ�����}�Ȥ�������������������������������������������������������������ݔ���Ё��ٔ������ͽ��ѡ�������������������Ѽ����}������͕������Ʌ�����(��������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ��������������������Ȁ�����쁍��ṍ�쀬���������������������������������}��m��m��t�􁵅����m��m��t���������������������������������������������(�������ݔ���ɕ��䁍������ѡ������}͍������}��ɔ���չ�ѥ����ͼ�ݔ������Ѽ�ɕ͕Ёͽ��(�������مɥ����́����ɔ�ݔ���������Ё������(�������(������Ȁ�����쁍��ṍ�쀬�������������������}ͥ���͍�ͥm��ul�t����������������}ͥ���͍�ͥm��ul�����������������}ͥ���͍�ͥm��ul�����������������}ͥ���͍�ͥm��ul���������������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ������������Ȁ�����쁍��ṍ�쀬�����������������������}ͥ����m��m��t�͍������}����ɕ������������������(���������ѕȁ�������������ф��չѥ���Ё������Ѽ�ѡ��хɝ�Ё����є(�������(������}����}�Ȁ��������Ȁ��Ȁ�쁝Ȁṝ�����Ȥ������������}����}�����������������Ȁ�����쁍��ṍ�쀬����������������������}Ё������ѡ�Ѐ����m��m��t���������������}����}��m��m��t�������������������������m��m��t�����������������������Ѐ����͙ݽɬ���ݽɭ}m��m��t�������������������Ё������ى�������������}m��m��t���������������������ɥ������͙ݽɬ��͙ݽɬ��ѡ�д񍽑}�����񝱽���}������������������������=�	��M��ѕ����а�͙ݽɬ��ى��������������}��m��m��t�����������������������������}����}��m��m��t����Ս�}��������������Ȱ������������������������}����}��m��m��t����������}��m��m��t����������������}����}�������͕}����}��m��m��t���������􀀀�����������������ȁ�����(����������}����}�Ȁ��͕}����}����������(���������������Ё����Ʌ��̰�����Ё͡�ձ����݅�������������ѡ�ɔ��ɔ�����՝̀촤(�������(����������}����}�Ȁ���������}�Ȥ����������ɕ�ɸ���}����}��(�����(����II=I�������%9QI90�II=H�%8�Y	H�9\�=�����������͔�͕����՜�ɕ���q��(��������������ብ��������������������}�Ȱ���}����}�Ȥ���������Ĥ��(￿