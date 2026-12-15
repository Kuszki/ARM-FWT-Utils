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

/**
 *
 * @defgroup arm_wt_q31_class arm_wt_q31
 *
 * @brief 32-bit floating point version of wavelet transform.
 * @see arm_wt_q31_class
 *
 * This is fixed point version of wavelet transform algorithm, slower to compute then q16_t
 * variant, but it provides better precission. To use this implementation create arm_wt_q31_instance
 * object and use arm_wt_q31_run method.
 *
 * @{
 *
 */

/**
 *
 * @file arm_wt_q31.h
 * @brief Implementation of q31_t wavelet transform.
 * @see arm_wt_q31_instance
 *
 * This file contains declarations for wavelet transform object in case of q31_t output
 * data type. Also it contains some data type related support functions.
 *
 */

/**
 *
 * @file arm_wt_q31.c
 * @brief Implementation of q31_t wavelet transform.
 * @see arm_wt_q31_instance
 *
 * This file contains dafinitions for wavelet transform object in case of q31_t output
 * data type. Also it contains some data type related support functions.
 *
 */

#ifndef ARM_WT_Q31_H
#define ARM_WT_Q31_H

#include "arm_wt_common.h"

/**
 * @brief Wavelet transform object.
 * @see arm_fwt_q31_init, arm_cwt_q31_init, arm_wt_q31_free, arm_wt_q31_run
 *
 * This structure holds the WT algorithm parameters and internal buffers used in data processing.
 *
 * Wavelet Transform instance is prepared to use with raw uint16_t ADC outputs. Data in question
 * is scaled and shifted calling arm_wt_q31_run. This algorithm is designed to run in cycle,
 * between subsequent ADC interrupts signed after conversion of N samples is done.
 *
 * This implementation uses IEEE 754 data format (1 sign bit and 15 fractional bits). You need
 * hardware FPU to keep good performance. If you need faster implementation but with worst
 * precission you can check arm_wt_q15_instance using q15 number format.
 *
 * Before using arm_wt_q31_run required fields must be filled and constructor arm_fwt_q31_init or
 * arm_cwt_q31_init must be executed. Fields to fill before running constructor are:
 * - arm_wt_q31_instance::c - low-pass FIR coefficients (stored in reverse order)
 * - arm_wt_q31_instance::b - high-pass FIR coefficients (stored in reverse order)
 * - arm_wt_q31_instance::scale - scale factor for ADC results (X = scale * ADC + bias)
 * - arm_wt_q31_instance::bias - shift value for ADC results (X = scale * ADC + bias)
 * - arm_wt_q31_instance::n_dec - decomposition levels (at least 1)
 * - arm_wt_q31_instance::n_len - input data length (number of ADC output values)
 * - arm_wt_q31_instance::c_len - number of FIR taps (length of c must be equal length of b)
 *
 * To init decimated (FWT) version you need to run arm_fwt_q31_init, where arm_cwt_q31_init
 * setup the undecimated (UFWT or CWT) version of algorithm.
 *
 * Fields set up after calling constructor are:
 * - arm_wt_q31_instance::out - pointer to n_dec+1 vectors containing usable output values
 * - arm_wt_q31_instance::buf - pointer to internal buffer containing all FIR outputs
 * - arm_wt_q31_instance::lens - vector of n_dec+1 elements with subsequent out item lengths
 * - arm_wt_q31_instance::in - internal input vector with extra items to store current FIR state
 * - arm_wt_q31_instance::offset - extra item count of buffers to store subsequent FIR states
 * - arm_wt_q31_instance::dec - decimation factor (1 in case of CWT and 2 in case of FWT)
 *
 * After using this object a destructor arm_wt_q31_free must be called to free all used resources.
 *
 */
typedef struct
{

     const q31_t* c; //!< Pointer to low-pass FIR coefficients (stored in reverse order)
     const q31_t* b; //!< Pointer to high-pass FIR coefficients (stored in reverse order)

     q31_t scale; //!< Scale factor for ADC results (X = scale * ADC + bias)
     q31_t bias; //!< Bias value for ADC results (X = scale * ADC + bias)

     size_t n_dec; //!< Number of decomposition levels (where n_dec > 1)
     size_t n_len; //!< Input vector data length (number of ADC output values)
     size_t c_len; //!< Number of FIR taps (length of c must be equal length of b)

     q31_t** out; //!< Public pointer to n_dec+1 read-only vectors containing usable output values
     q31_t** buf; //!< Private pointer to internal buffer containing all FIR outputs

     size_t* lens; //!< Public vector of n_dec+1 elements with subsequent output vectors length
     q31_t* in; //!< Private internal input vector with extra items to store current FIR state

     size_t offset; //!< Read-only extra item count of buffers to store subsequent FIR states
     size_t dec; //!< Read-only decimation option (0 in case of CWT and 1 in case of FWT)

} arm_wt_q31_instance;

/**
 * @brief Constructor of arm_wt_q31_instance in case of FWT
 * @param instance [in,out] Filled arm_wt_q31_instance structure
 * @return Error code or arm_wt_status::WT_STATUS_SUCCESS
 * @see arm_wt_q31_instance, arm_wt_status
 *
 * This function constructs FWT object according to pre-filled info. All required fields mentioned
 * in arm_wt_q31_instance must be filled before running this function.
 *
 * In case of FWT output values stored at arm_wt_q31_instance::out consists of N = n_dec+1 elements
 * containing various number of output coefficients. Check arm_wt_q31_instance::lens to determine
 * n-th output vector length.
 *
 */
arm_wt_status arm_fwt_q31_init(arm_wt_q31_instance* instance);

/**
 * @brief Constructor of arm_wt_q31_instance in case of CWT
 * @param instance [in,out] Filled arm_wt_q31_instance struct
 * @return Error code or arm_wt_status::WT_STATUS_SUCCESS
 * @see arm_wt_q31_instance, arm_wt_status
 *
 * This function constructs CWT object according to pre-filled info. All required fields mentioned
 * in arm_wt_q31_instance must be filled before running this function.
 *
 * In case of CWT output values stored at arm_wt_q31_instance::out consists of N = n_dec+1 elements
 * containing the same number of output coefficients equal to arm_wt_q31_instance::n_len. To enable
 * compatibility arm_wt_q31_instance::lens still can be used to determine n-th output vector length.
 *
 */
arm_wt_status arm_cwt_q31_init(arm_wt_q31_instance* instance);

/**
 * @brief Destructor of arm_wt_q31_instance
 * @param instance [in] Instance of arm_wt_q31_instance to free
 *
 * This function frees all allocated data buffers. All fields remains untouched and can be used
 * again after calling arm_fwt_q31_init or arm_cwt_q31_init constructor.
 *
 */
void arm_wt_q31_free(arm_wt_q31_instance* instance);

/**
 * @brief Perform WT algorithm for given input data.
 * @param instance [in,out] Instance of arm_wt_q31_instance to use
 * @param in [in] Pointer to ADC results buffer
 * @see arm_wt_q31_instance, arm_fwt_q31_init, arm_cwt_q31_init
 *
 * This function performs single run of WT algorithm using given instance and input data.
 * The length of in must be equal to arm_wt_q31_instance::n_len. Provided input is scaled
 * and shifted according to formula in' = scale * in + shift. All FIR states are stored in
 * internal arm_wt_q31_instance buffer. Output is stored in arm_wt_q31_instance::out.
 *
 */
void arm_wt_q31_run(
  arm_wt_q31_instance* instance,
  const uint16_t* in);

/**
 * @brief Perform uint16_t -> q31_t conversion with scale and bias
 * @param in [in] Input data pointer
 * @param out [out] Output data pointer
 * @param len [in] Number of elements to convert
 * @param scale [in] Scale factor
 * @param bias [in] Shift value
 *
 * This function performs uint16_t -> q31_t conversion with scale and bias according
 * to formula out = scale * in + bias. Input and output buffers must be length of at least
 * len. This function unroll loop using 4 MAC operations per iteration.
 *
 */
void arm_wt_q31_scale(
  const uint16_t* in,
  q31_t* out,
  const size_t len,
  const q31_t scale,
  const q31_t bias);

/**
 * @brief Copy q31_t from source to destination without any changes
 * @param src [in] Source data pointer
 * @param dst [out] Destination data pointer
 * @param len [in] Number of elements to copy
 *
 * This function performs q31_t -> q31_t copy without any changes. Input and output buffers
 * must be length of at least len. This function unroll loop using 4 operations per iteration.
 *
 */
void arm_wt_q31_copy(
  const q31_t* src,
  q31_t* dst,
  const size_t len);

/**
 * @brief Zero-fill q31_t matrix
 * @param dst [out] Destination data pointer
 * @param len [in] Number of elements to process
 *
 * This function performs q31_t zero set. Output buffer must be length of at least len. This
 * function unroll loop using 4 operations per iteration.
 *
 */
void arm_wt_q31_zero(
  q31_t* dst,
  const size_t len);

/**
 * @brief Perform FIR operation for pair of filters
 * @param in [in] Input data pointer
 * @param out_lp [out] Output data pointer for low-pass coefficients
 * @param out_hp [out] Output data pointer for high-pass coefficients
 * @param n_len [in] Number of input data items
 * @param c [in] Pointer to low-pass FIR coefficients
 * @param b [in] Pointer to high-pass FIR coefficients
 * @param c_len [in] Number FIR coefficients
 *
 * This function perform parallel input signal decomposition using given FIR coefficients. The length
 * of out_lp and out_hp must be at least n_len. The length of c and b must be the same and equal
 * to c_len. The actual length of in must be n_len+c_len-1 where the first c_len-1 elements contains
 * previous input values (equivalent to given boundary conditions).
 *
 */
void arm_wt_q31_cwt(
  const q31_t* in,
  q31_t* out_lp,
  q31_t* out_hp,
  const size_t n_len,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len);

/**
 * @brief Perform FIR with decimation for pair of filters
 * @param in [in] Input data pointer
 * @param out_lp [out] Output data pointer for low-pass coefficients
 * @param out_hp [out] Output data pointer for high-pass coefficients
 * @param n_len [in] Number of input data items
 * @param c [in] Pointer to low-pass FIR coefficients
 * @param b [in] Pointer to high-pass FIR coefficients
 * @param c_len [in] Number FIR coefficients
 *
 * This function perform parallel input signal decomposition using given FIR coefficients. The length
 * of out_lp and out_hp must be at least n_len / 2. The length of c and b must be the same and equal
 * to c_len. The actual length of in must be n_len+c_len-1 where the first c_len-1 elements contains
 * previous input values (equivalent to given boundary conditions).
 *
 */
void arm_wt_q31_fwt(
  const q31_t* in,
  q31_t* out_lp,
  q31_t* out_hp,
  const size_t n_len,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len);

/**
 * @brief Perform single-run FWT algorithm
 * @param in [in] Input data pointer
 * @param out [out] Output coefficients pointer
 * @param n_len [in] Number of input data items
 * @param n_dec [in] Number of decomposition iterations
 * @param c [in] Pointer to low-pass FIR coefficients
 * @param b [in] Pointer to high-pass FIR coefficients
 * @param c_len [in] Number FIR coefficients
 *
 * This function perform parallel input signal decomposition using given FIR coefficients. Decomposition
 * is repeated n_dec times, where input of next level is low-pass output from previous level. The length
 * of out_lp and out_hp must be at least n_len / inc. The length of c and b must be the same and equal
 * to c_len. The actual length of in must be n_len+c_len-1 where the last c_len-1 elements contains
 * previous input values (equivalent to given boundary conditions).
 *
 */
void arm_wt_q31_mallat(
  const q31_t* in,
  q31_t* out,
  size_t n_len,
  size_t n_dec,
  const q31_t* c,
  const q31_t* b,
  const size_t c_len);

/** @} */

#endif
