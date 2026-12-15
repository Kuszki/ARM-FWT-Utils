/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *                                                                         *
 *  Wavelet Transform Toolbox for ARM Cortex-M4 flatform                   *
 *  Copyright (C) 2026  Łukasz "Kuszki" Dróżdż  lukasz.kuszki@gmail.com    *
 *                                                                         *
 *  This program is free software: you can redistribute it and/or modify   *
 *  it under the terms of the GNU General Public License as published by   *
 *  the  Free Software Foundation, either  version 3 of the  License, or   *
 *  (at your option) any later version.                                    *
 *                                                                         *
 *  This  program  is  distributed  in the hope  that it will be useful,   *
 *  but WITHOUT ANY  WARRANTY;  without  even  the  implied  warranty of   *
 *  MERCHANTABILITY  or  FITNESS  FOR  A  PARTICULAR  PURPOSE.  See  the   *
 *  GNU General Public License for more details.                           *
 *                                                                         *
 *  You should have  received a copy  of the  GNU General Public License   *
 *  along with this program. If not, see http://www.gnu.org/licenses/.     *
 *                                                                         *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "arm_wt_q31.h"

#include <stdlib.h>

arm_wt_status arm_fwt_q31_init(arm_wt_q31_instance* instance)
{
     if (!instance->n_len) return WT_WRONG_NLEN;
     if (!instance->c_len) return WT_WRONG_CLEN;

     if (!instance->c || !instance->b) return WT_WRONG_CPTR;

     if ((instance->n_len >> (instance->n_dec - 1)) < instance->c_len) return WT_WRONG_NDEC;

     instance->offset = instance->c_len - 1;
     instance->dec = 1;

     instance->buf = malloc((instance->n_dec * 2) * sizeof(q31_t*));
     instance->out = malloc((instance->n_dec + 1) * sizeof(q31_t*));

     instance->lens = malloc((instance->n_dec + 1) * sizeof(size_t));

     instance->in = malloc((instance->n_len + instance->offset) * sizeof(q31_t));

     for (size_t i = 0; i < instance->n_dec; ++i)
     {
          const size_t curr_len = instance->c_len + (instance->n_len >> (i + 1)) - 1;

          instance->buf[2 * i] = malloc(curr_len * sizeof(q31_t));
          instance->buf[2 * i + 1] = malloc(curr_len * sizeof(q31_t));

          arm_wt_q31_zero(instance->buf[2 * i], curr_len);
          arm_wt_q31_zero(instance->buf[2 * i + 1], curr_len);
     }

     for (size_t i = 0; i < instance->n_dec; ++i)
     {
          instance->out[i] = instance->buf[2 * i] + instance->offset;
          instance->lens[i] = instance->n_len >> (i + 1);
     }

     instance->out[instance->n_dec] = instance->buf[2 * instance->n_dec - 1] + instance->offset;
     instance->lens[instance->n_dec] = instance->lens[instance->n_dec - 1];

     arm_wt_q31_zero(instance->in, instance->n_len + instance->offset);

     return WT_STATUS_SUCCESS;
}

arm_wt_status arm_cwt_q31_init(arm_wt_q31_instance* instance)
{
     if (!instance->n_len) return WT_WRONG_NLEN;
     if (!instance->c_len) return WT_WRONG_CLEN;

     if (!instance->c || !instance->b) return WT_WRONG_CPTR;

     if ((instance->n_len >> (instance->n_dec - 1)) < instance->c_len) return WT_WRONG_NDEC;

     instance->offset = instance->c_len - 1;
     instance->dec = 0;

     const size_t curr_len = (instance->n_len + instance->offset);

     instance->buf = malloc((instance->n_dec * 2) * sizeof(q31_t*));
     instance->out = malloc((instance->n_dec + 1) * sizeof(q31_t*));

     instance->lens = malloc((instance->n_dec + 1) * sizeof(size_t));

     instance->in = malloc(curr_len * sizeof(q31_t));

     for (size_t i = 0; i < instance->n_dec; ++i)
     {
          instance->buf[2 * i] = malloc(curr_len * sizeof(q31_t));
          instance->buf[2 * i + 1] = malloc(curr_len * sizeof(q31_t));

          arm_wt_q31_zero(instance->buf[2 * i], curr_len);
          arm_wt_q31_zero(instance->buf[2 * i + 1], curr_len);
     }

     for (size_t i = 0; i < instance->n_dec; ++i)
     {
          instance->out[i] = instance->buf[2 * i] + instance->offset;
          instance->lens[i] = instance->n_len;
     }

     instance->out[instance->n_dec] = instance->buf[2 * instance->n_dec - 1] + instance->offset;
     instance->lens[instance->n_dec] = instance->lens[instance->n_dec - 1];

     arm_wt_q31_zero(instance->in, instance->n_len + instance->offset);

     return WT_STATUS_SUCCESS;
}

void arm_wt_q31_free(arm_wt_q31_instance* instance)
{
     for (int32_t i = instance->n_dec * 2 - 1; i >= 0; --i)
     {
          free(instance->buf[i]);
     }

     free(instance->in);
     free(instance->lens);
     free(instance->out);
     free(instance->buf);
}

void arm_wt_q31_run(
  arm_wt_q31_instance* instance,
  const uint16_t* in)
{
     arm_wt_q31_copy(
       instance->in + instance->n_len,
       instance->in,
       instance->offset);

     arm_wt_q31_scale(
       in,
       instance->in + instance->offset,
       instance->n_len,
       instance->scale,
       instance->bias);

     if (instance->n_dec > 1) arm_wt_q31_copy(
       instance->buf[1] + instance->lens[0],
       instance->buf[1],
       instance->offset);

     if (instance->dec) arm_wt_q31_fwt(
       instance->in,
       instance->buf[1] + instance->offset,
       instance->buf[0] + instance->offset,
       instance->n_len,
       instance->c,
       instance->b,
       instance->c_len);
     else arm_wt_q31_cwt(
       instance->in,
       instance->buf[1] + instance->offset,
       instance->buf[0] + instance->offset,
       instance->n_len,
       instance->c,
       instance->b,
       instance->c_len);

     for (size_t i = 1; i < instance->n_dec; ++i)
     {
          if (instance->n_dec != i + 1) arm_wt_q31_copy(
            instance->buf[2 * i + 1] + instance->lens[i],
            instance->buf[2 * i + 1],
            instance->offset);

          if (instance->dec) arm_wt_q31_fwt(
            instance->buf[2 * i - 1],
            instance->buf[2 * i + 1] + instance->offset,
            instance->buf[2 * i] + instance->offset,
            instance->lens[i - 1],
            instance->c,
            instance->b,
            instance->c_len);
          else arm_wt_q31_cwt(
            instance->buf[2 * i - 1],
            instance->buf[2 * i + 1] + instance->offset,
            instance->buf[2 * i] + instance->offset,
            instance->n_len,
            instance->c,
            instance->b,
            instance->c_len);
     }
}

void arm_wt_q31_scale(
  const uint16_t* in,
  q31_t* out,
  const size_t len,
  const q31_t shift,
  const q31_t bias)
{
     size_t blk = len >> 2;
     size_t rem = len & 3;

     if (bias && shift)
     {
          while (blk--)
          {
               *out++ = (*in++ + bias) << shift;
               *out++ = (*in++ + bias) << shift;
               *out++ = (*in++ + bias) << shift;
               *out++ = (*in++ + bias) << shift;
          }

          while (rem--)
          {
               *out++ = (*in++ + bias) << shift;
          }
     }
     else if (bias)
     {
          while (blk--)
          {
               *out++ = *in++ + bias;
               *out++ = *in++ + bias;
               *out++ = *in++ + bias;
               *out++ = *in++ + bias;
          }

          while (rem--)
          {
               *out++ = *in++ + bias;
          }
     }
     else if (shift)
     {
          while (blk--)
          {
               *out++ = *in++ << shift;
               *out++ = *in++ << shift;
               *out++ = *in++ << shift;
               *out++ = *in++ << shift;
          }

          while (rem--)
          {
               *out++ = *in++ << shift;
          }
     }
     else
     {
          while (blk--)
          {
               *out++ = *in++;
               *out++ = *in++;
               *out++ = *in++;
               *out++ = *in++;
          }

          while (rem--)
          {
               *out++ = *in++;
          }
     }
}

void arm_wt_q31_fwt(
  const q31_t* in,
  q31_t* out_lp,
  q31_t* out_hp,
  const size_t n_len,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len)
{
     const q31_t *ip0, *ip1, *ip2, *ip3;
     const q31_t *cp, *bp;

     q31_t al0, al1, al2, al3;
     q31_t ah0, ah1, ah2, ah3;

     q31_t x0, x1, x2, x3;
     q31_t c0, b0;

     size_t cnt_a, cnt_b;

     cnt_a = n_len >> 3;

     while (cnt_a)
     {
          cp = c;
          bp = b;

          ip0 = in;
          ip1 = ip0 + 2;
          ip2 = ip1 + 2;
          ip3 = ip2 + 2;

          al0 = 0;
          al1 = 0;
          al2 = 0;
          al3 = 0;

          ah0 = 0;
          ah1 = 0;
          ah2 = 0;
          ah3 = 0;

          cnt_b = c_len >> 2;

          while (cnt_b)
          {
               c0 = *cp++;
               b0 = *bp++;

               x0 = *ip0++;
               x1 = *ip1++;
               x2 = *ip2++;
               x3 = *ip3++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;

               x0 = *ip0++;
               x1 = *ip1++;
               x2 = *ip2++;
               x3 = *ip3++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;

               x0 = *ip0++;
               x1 = *ip1++;
               x2 = *ip2++;
               x3 = *ip3++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;

               x0 = *ip0++;
               x1 = *ip1++;
               x2 = *ip2++;
               x3 = *ip3++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               cnt_b -= 1;
          }

          cnt_b = c_len & 3;

          while (cnt_b)
          {
               c0 = *cp++;
               b0 = *bp++;

               x0 = *ip0++;
               x1 = *ip1++;
               x2 = *ip2++;
               x3 = *ip3++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               cnt_b -= 1;
          }

          *out_lp++ = (q31_t)(al0 << 1);
          *out_lp++ = (q31_t)(al1 << 1);
          *out_lp++ = (q31_t)(al2 << 1);
          *out_lp++ = (q31_t)(al3 << 1);

          *out_hp++ = (q31_t)(ah0 << 1);
          *out_hp++ = (q31_t)(ah1 << 1);
          *out_hp++ = (q31_t)(ah2 << 1);
          *out_hp++ = (q31_t)(ah3 << 1);

          in += 8;

          cnt_a -= 1;
     }

     cnt_a = (n_len >> 1) & 3;

     while (cnt_a)
     {
          cp = c;
          bp = b;

          ip0 = in;

          al0 = 0;
          ah0 = 0;

          cnt_b = c_len >> 2;

          while (cnt_b)
          {
               x0 = *ip0++;
               x1 = *ip0++;
               x2 = *ip0++;
               x3 = *ip0++;

               al0 = __SMMLA(x0, *cp++, al0);
               al0 = __SMMLA(x1, *cp++, al0);
               al0 = __SMMLA(x2, *cp++, al0);
               al0 = __SMMLA(x3, *cp++, al0);

               ah0 = __SMMLA(x0, *bp++, ah0);
               ah0 = __SMMLA(x1, *bp++, ah0);
               ah0 = __SMMLA(x2, *bp++, ah0);
               ah0 = __SMMLA(x3, *bp++, ah0);

               cnt_b -= 1;
          }

          cnt_b = c_len & 3;

          while (cnt_b)
          {
               x0 = *ip0++;

               al0 = __SMMLA(x0, *cp++, al0);
               ah0 = __SMMLA(x0, *bp++, ah0);

               cnt_b -= 1;
          }

          *out_lp++ = (q31_t)(al0 < 1);
          *out_hp++ = (q31_t)(ah0 < 1);

          in += 2;

          cnt_a -= 1;
     }
}

void arm_wt_q31_cwt(
  const q31_t* in,
  q31_t* out_lp,
  q31_t* out_hp,
  const size_t n_len,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len)
{
     const q31_t *ip, *cp, *bp;

     q31_t al0, al1, al2, al3;
     q31_t ah0, ah1, ah2, ah3;

     q31_t x0, x1, x2, x3;
     q31_t c0, b0;

     size_t cnt_a, cnt_b;

     cnt_a = n_len >> 2;

     while (cnt_a)
     {
          ip = in;
          cp = c;
          bp = b;

          al0 = 0;
          al1 = 0;
          al2 = 0;
          al3 = 0;

          ah0 = 0;
          ah1 = 0;
          ah2 = 0;
          ah3 = 0;

          x0 = *ip++;
          x1 = *ip++;
          x2 = *ip++;

          cnt_b = c_len >> 2;

          while (cnt_b)
          {
               c0 = *cp++;
               b0 = *bp++;
               x3 = *ip++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;
               x0 = *ip++;

               al0 = __SMMLA(x1, c0, al0);
               al1 = __SMMLA(x2, c0, al1);
               al2 = __SMMLA(x3, c0, al2);
               al3 = __SMMLA(x0, c0, al3);

               ah0 = __SMMLA(x1, b0, ah0);
               ah1 = __SMMLA(x2, b0, ah1);
               ah2 = __SMMLA(x3, b0, ah2);
               ah3 = __SMMLA(x0, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;
               x1 = *ip++;

               al0 = __SMMLA(x2, c0, al0);
               al1 = __SMMLA(x3, c0, al1);
               al2 = __SMMLA(x0, c0, al2);
               al3 = __SMMLA(x1, c0, al3);

               ah0 = __SMMLA(x2, b0, ah0);
               ah1 = __SMMLA(x3, b0, ah1);
               ah2 = __SMMLA(x0, b0, ah2);
               ah3 = __SMMLA(x1, b0, ah3);

               c0 = *cp++;
               b0 = *bp++;
               x2 = *ip++;

               al0 = __SMMLA(x3, c0, al0);
               al1 = __SMMLA(x0, c0, al1);
               al2 = __SMMLA(x1, c0, al2);
               al3 = __SMMLA(x2, c0, al3);

               ah0 = __SMMLA(x3, b0, ah0);
               ah1 = __SMMLA(x0, b0, ah1);
               ah2 = __SMMLA(x1, b0, ah2);
               ah3 = __SMMLA(x2, b0, ah3);

               cnt_b -= 1;
          }

          cnt_b = c_len & 3;

          while (cnt_b)
          {
               c0 = *cp++;
               b0 = *bp++;
               x3 = *ip++;

               al0 = __SMMLA(x0, c0, al0);
               al1 = __SMMLA(x1, c0, al1);
               al2 = __SMMLA(x2, c0, al2);
               al3 = __SMMLA(x3, c0, al3);

               ah0 = __SMMLA(x0, b0, ah0);
               ah1 = __SMMLA(x1, b0, ah1);
               ah2 = __SMMLA(x2, b0, ah2);
               ah3 = __SMMLA(x3, b0, ah3);

               x0 = x1;
               x1 = x2;
               x2 = x3;

               cnt_b -= 1;
          }

          *out_lp++ = (q31_t)(al0 << 1);
          *out_lp++ = (q31_t)(al1 << 1);
          *out_lp++ = (q31_t)(al2 << 1);
          *out_lp++ = (q31_t)(al3 << 1);

          *out_hp++ = (q31_t)(ah0 << 1);
          *out_hp++ = (q31_t)(ah1 << 1);
          *out_hp++ = (q31_t)(ah2 << 1);
          *out_hp++ = (q31_t)(ah3 << 1);

          in += 4;

          cnt_a -= 1;
     }

     cnt_a = n_len & 3;

     while (cnt_a)
     {
          cp = c;
          bp = b;

          ip = in;

          al0 = 0;
          ah0 = 0;

          cnt_b = c_len >> 2;

          while (cnt_b)
          {
               x0 = *ip++;
               x1 = *ip++;
               x2 = *ip++;
               x3 = *ip++;

               al0 = __SMMLA(x0, *cp++, al0);
               al0 = __SMMLA(x1, *cp++, al0);
               al0 = __SMMLA(x2, *cp++, al0);
               al0 = __SMMLA(x3, *cp++, al0);

               ah0 = __SMMLA(x0, *bp++, ah0);
               ah0 = __SMMLA(x1, *bp++, ah0);
               ah0 = __SMMLA(x2, *bp++, ah0);
               ah0 = __SMMLA(x3, *bp++, ah0);

               cnt_b -= 1;
          }

          cnt_b = c_len & 3;

          while (cnt_b)
          {
               x0 = *ip++;

               al0 = __SMMLA(x0, *cp++, al0);
               ah0 = __SMMLA(x0, *bp++, ah0);

               cnt_b -= 1;
          }

          *out_lp++ = (q31_t)(al0 << 1);
          *out_hp++ = (q31_t)(ah0 << 1);

          in += 1;

          cnt_a -= 1;
     }
}

void arm_wt_q31_copy(
  const q31_t* src,
  q31_t* dst,
  const size_t len)
{
     size_t blk = len >> 2;
     size_t rem = len & 3;

     while (blk--)
     {
          *dst++ = *src++;
          *dst++ = *src++;
          *dst++ = *src++;
          *dst++ = *src++;
     }

     while (rem--)
     {
          *dst++ = *src++;
     }
}

void arm_wt_q31_zero(
  q31_t* dst,
  const size_t len)
{
     size_t blk = len >> 2;
     size_t rem = len & 3;

     while (blk--)
     {
          *dst++ = 0;
          *dst++ = 0;
          *dst++ = 0;
          *dst++ = 0;
     }

     while (rem--)
     {
          *dst++ = 0;
     }
}

void arm_wt_q31_mallat(
  const q31_t* in,
  q31_t* out,
  size_t n_len,
  size_t n_dec,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len)
{
     const size_t c_len_m1 = c_len - 1;

     q31_t
       tmp_a[n_len / 2 + c_len_m1],
       tmp_b[n_len / 2 + c_len_m1];

     const q31_t* _in = in;
     q31_t* _out = tmp_a;

     while (n_dec--)
     {
          const size_t n_len_p2 = n_len >> 1;

          if (n_dec)
          {
               arm_wt_q31_fwt(_in, _out, out + n_len_p2, n_len, c, b, c_len);
               arm_wt_q31_copy(_out, _out + n_len_p2, c_len_m1);
          }
          else
          {
               arm_wt_q31_fwt(_in, out, out + n_len_p2, n_len, c, b, c_len);
          }

          if (_out == tmp_a)
          {
               _out = tmp_b;
               _in = tmp_a;
          }
          else
          {
               _out = tmp_a;
               _in = tmp_b;
          }

          n_len = n_len_p2;
     }
}
