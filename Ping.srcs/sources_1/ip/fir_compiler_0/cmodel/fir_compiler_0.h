
//------------------------------------------------------------------------------
// (c) Copyright 2014 Xilinx, Inc. All rights reserved.
//
// This file contains confidential and proprietary information
// of Xilinx, Inc. and is protected under U.S. and
// international copyright and other intellectual property
// laws.
//
// DISCLAIMER
// This disclaimer is not a license and does not grant any
// rights to the materials distributed herewith. Except as
// otherwise provided in a valid license issued to you by
// Xilinx, and to the maximum extent permitted by applicable
// law: (1) THESE MATERIALS ARE MADE AVAILABLE "AS IS" AND
// WITH ALL FAULTS, AND XILINX HEREBY DISCLAIMS ALL WARRANTIES
// AND CONDITIONS, EXPRESS, IMPLIED, OR STATUTORY, INCLUDING
// BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, NON-
// INFRINGEMENT, OR FITNESS FOR ANY PARTICULAR PURPOSE; and
// (2) Xilinx shall not be liable (whether in contract or tort,
// including negligence, or under any other theory of
// liability) for any loss or damage of any kind or nature
// related to, arising under or in connection with these
// materials, including for any direct, or any indirect,
// special, incidental, or consequential loss or damage
// (including loss of data, profits, goodwill, or any type of
// loss or damage suffered as a result of any action brought
// by a third party) even if such damage or loss was
// reasonably foreseeable or Xilinx had been advised of the
// possibility of the same.
//
// CRITICAL APPLICATIONS
// Xilinx products are not designed or intended to be fail-
// safe, or for use in any application requiring fail-safe
// performance, such as life-support or safety devices or
// systems, Class III medical devices, nuclear facilities,
// applications related to the deployment of airbags, or any
// other applications that could lead to death, personal
// injury, or severe property or environmental damage
// (individually and collectively, "Critical
// Applications"). Customer assumes the sole risk and
// liability of any use of Xilinx products in Critical
// Applications, subject only to applicable laws and
// regulations governing limitations on product liability.
//
// THIS COPYRIGHT NOTICE AND DISCLAIMER MUST BE RETAINED AS
// PART OF THIS FILE AT ALL TIMES.
//------------------------------------------------------------------------------ 
//
// C Model configuration for the "fir_compiler_0" instance.
//
//------------------------------------------------------------------------------
//
// coefficients: 10,-1,-25,-78,-167,-291,-440,-589,-706,-760,-724,-592,-379,-124,121,301,376,334,194,5,-171,-278,-283,-188,-30,134,244,260,177,26,-133,-241,-255,-168,-13,150,256,262,162,-6,-177,-282,-275,-157,30,212,315,293,150,-61,-256,-355,-313,-140,99,308,401,334,125,-145,-369,-452,-353,-103,203,441,509,370,71,-274,-524,-571,-384,-28,360,620,638,392,-31,-465,-733,-711,-393,109,596,865,791,383,-212,-758,-1024,-880,-358,352,966,1221,983,314,-542,-1240,-1475,-1107,-238,813,1622,1823,1269,112,-1226,-2200,-2351,-1506,113,1931,3204,3291,1932,-584,-3437,-5482,-5598,-3074,2101,9149,16662,22954,26536,26536,22954,16662,9149,2101,-3074,-5598,-5482,-3437,-584,1932,3291,3204,1931,113,-1506,-2351,-2200,-1226,112,1269,1823,1622,813,-238,-1107,-1475,-1240,-542,314,983,1221,966,352,-358,-880,-1024,-758,-212,383,791,865,596,109,-393,-711,-733,-465,-31,392,638,620,360,-28,-384,-571,-524,-274,71,370,509,441,203,-103,-353,-452,-369,-145,125,334,401,308,99,-140,-313,-355,-256,-61,150,293,315,212,30,-157,-275,-282,-177,-6,162,262,256,150,-13,-168,-255,-241,-133,26,177,260,244,134,-30,-188,-283,-278,-171,5,194,334,376,301,121,-124,-379,-592,-724,-760,-706,-589,-440,-291,-167,-78,-25,-1,10
// chanpats: 173
// name: fir_compiler_0
// filter_type: 0
// rate_change: 0
// interp_rate: 1
// decim_rate: 1
// zero_pack_factor: 1
// coeff_padding: 6
// num_coeffs: 254
// coeff_sets: 1
// reloadable: 0
// is_halfband: 0
// quantization: 0
// coeff_width: 16
// coeff_fract_width: 0
// chan_seq: 0
// num_channels: 1
// num_paths: 1
// data_width: 12
// data_fract_width: 0
// output_rounding_mode: 0
// output_width: 31
// output_fract_width: 0
// config_method: 0

const double fir_compiler_0_coefficients[254] = {10,-1,-25,-78,-167,-291,-440,-589,-706,-760,-724,-592,-379,-124,121,301,376,334,194,5,-171,-278,-283,-188,-30,134,244,260,177,26,-133,-241,-255,-168,-13,150,256,262,162,-6,-177,-282,-275,-157,30,212,315,293,150,-61,-256,-355,-313,-140,99,308,401,334,125,-145,-369,-452,-353,-103,203,441,509,370,71,-274,-524,-571,-384,-28,360,620,638,392,-31,-465,-733,-711,-393,109,596,865,791,383,-212,-758,-1024,-880,-358,352,966,1221,983,314,-542,-1240,-1475,-1107,-238,813,1622,1823,1269,112,-1226,-2200,-2351,-1506,113,1931,3204,3291,1932,-584,-3437,-5482,-5598,-3074,2101,9149,16662,22954,26536,26536,22954,16662,9149,2101,-3074,-5598,-5482,-3437,-584,1932,3291,3204,1931,113,-1506,-2351,-2200,-1226,112,1269,1823,1622,813,-238,-1107,-1475,-1240,-542,314,983,1221,966,352,-358,-880,-1024,-758,-212,383,791,865,596,109,-393,-711,-733,-465,-31,392,638,620,360,-28,-384,-571,-524,-274,71,370,509,441,203,-103,-353,-452,-369,-145,125,334,401,308,99,-140,-313,-355,-256,-61,150,293,315,212,30,-157,-275,-282,-177,-6,162,262,256,150,-13,-168,-255,-241,-133,26,177,260,244,134,-30,-188,-283,-278,-171,5,194,334,376,301,121,-124,-379,-592,-724,-760,-706,-589,-440,-291,-167,-78,-25,-1,10};

const xip_fir_v7_2_pattern fir_compiler_0_chanpats[1] = {P_BASIC};

static xip_fir_v7_2_config gen_fir_compiler_0_config() {
  xip_fir_v7_2_config config;
  config.name                = "fir_compiler_0";
  config.filter_type         = 0;
  config.rate_change         = XIP_FIR_INTEGER_RATE;
  config.interp_rate         = 1;
  config.decim_rate          = 1;
  config.zero_pack_factor    = 1;
  config.coeff               = &fir_compiler_0_coefficients[0];
  config.coeff_padding       = 6;
  config.num_coeffs          = 254;
  config.coeff_sets          = 1;
  config.reloadable          = 0;
  config.is_halfband         = 0;
  config.quantization        = XIP_FIR_INTEGER_COEFF;
  config.coeff_width         = 16;
  config.coeff_fract_width   = 0;
  config.chan_seq            = XIP_FIR_BASIC_CHAN_SEQ;
  config.num_channels        = 1;
  config.init_pattern        = fir_compiler_0_chanpats[0];
  config.num_paths           = 1;
  config.data_width          = 12;
  config.data_fract_width    = 0;
  config.output_rounding_mode= XIP_FIR_FULL_PRECISION;
  config.output_width        = 31;
  config.output_fract_width  = 0,
  config.config_method       = XIP_FIR_CONFIG_SINGLE;
  return config;
}

const xip_fir_v7_2_config fir_compiler_0_config = gen_fir_compiler_0_config();

