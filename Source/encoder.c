/*
    Copyright 2021 codenocold codenocold@qq.com
    Address : https://github.com/codenocold/dgm
    This file is part of the dgm firmware.
    The dgm firmware is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
    The dgm firmware is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "encoder.h"
#include "pwm_curr.h"
#include "usr_config.h"
#include "util.h"
#include "foc.h"
#include "modbus_rtu.h"

tKTH7812  KTH7812;
tEncoder Encoder;

void ENCODER_init(void)
{
    // Init
    Encoder.raw                 = 0;
    Encoder.count_in_cpr        = 0;
    Encoder.count_in_cpr_prev   = 0;
    Encoder.shadow_count        = 0;
    Encoder.pos_cpr_counts      = 0;
    Encoder.vel_estimate_counts = 0;
    Encoder.pos                 = 0;
    Encoder.vel                 = 0;
    Encoder.phase               = 0;
    Encoder.phase_vel           = 0;
    Encoder.interpolation       = 0;

    int   encoder_pll_bw   = 500;
    float bandwidth        = MIN(encoder_pll_bw, 0.25f * PWM_FREQUENCY);
    Encoder.pll_kp         = 2.0f * bandwidth;           // basic conversion to discrete time
    Encoder.pll_ki         = 0.25f * SQ(Encoder.pll_kp); // Critically damped
    Encoder.snap_threshold = 0.5f * CURRENT_MEASURE_PERIOD * Encoder.pll_ki;
}
void calculate_init_raw(void)
{
  int  raw_diff=Encoder.count_in_cpr-UsrConfig.encoder_Zero;
	while (raw_diff > +ENCODER_CPR_DIV)	raw_diff -= ENCODER_CPR;
	while (raw_diff < -ENCODER_CPR_DIV)	raw_diff += ENCODER_CPR;
	
	Encoder.shadow_count = raw_diff;		
	printf("the current pos is =%3.3f\r\n",(float )raw_diff/ENCODER_CPR_F);
}

bool ENCODER_sample(void)
{
    uint8_t               data[3];
    uint32_t              timeout_cnt;
    static const uint32_t timeout_cnt_max = 10;

    // CS
    NCS_RESET();

		timeout_cnt = 0;
		while(0 == (SPI_STAT(SPI2) & SPI_FLAG_TBE)){ if(timeout_cnt ++ > timeout_cnt_max){goto TIMEOUT;}} /*!< transmit buffer empty flag */
		SPI_DATA(SPI2) = 0x00; /*!< SPI data register */
		timeout_cnt = 0;
		while(0 == (SPI_STAT(SPI2) & SPI_FLAG_RBNE)){ if(timeout_cnt ++ > timeout_cnt_max){goto TIMEOUT;}} /*!< receive buffer not empty flag */
		data[0] = ((uint16_t)SPI_DATA(SPI2)); /*!< SPI data register */
		
		timeout_cnt = 0;
		while(0 == (SPI_STAT(SPI2) & SPI_FLAG_TBE)){ if(timeout_cnt ++ > timeout_cnt_max){goto TIMEOUT;}} /*!< transmit buffer empty flag */
		SPI_DATA(SPI2) = 0x00; /*!< SPI data register */
		timeout_cnt = 0;
		while(0 == (SPI_STAT(SPI2) & SPI_FLAG_RBNE)){ if(timeout_cnt ++ > timeout_cnt_max){goto TIMEOUT;}} /*!< receive buffer not empty flag */
		data[1] = ((uint16_t)SPI_DATA(SPI2)); /*!< SPI data register */
		
		NCS_SET();
		KTH7812 .angle = (data[0] << 8) | data[1];//Ê¹ÓÃ16Î»		
		return true;	
	
		TIMEOUT:
			LED0_ACT_SET()	;
			NCS_SET();
			return false;				
}

void ENCODER_loop(void)
{
    
	uint32_t Angle=(U2_Rx_Buf[2]<<11)|(U2_Rx_Buf[3]<<3)|(U2_Rx_Buf[4]>>5);

//		 Encoder.raw = Angle;
	
		if (UsrConfig.encoder_dir == +1) {
				Encoder.raw = Angle;
		} else {
				Encoder.raw = (ENCODER_CPR-1 - Angle);
		}
				
    /* Linearization */
    int off_1      = UsrConfig.offset_lut[(Encoder.raw) >> 9];             // lookup table lower entry
    int off_2      = UsrConfig.offset_lut[((Encoder.raw >> 9) + 1) % 128]; // lookup table higher entry
    int off_interp = off_1+ ((off_2 - off_1) * (Encoder.raw - ((Encoder.raw >> 9) << 9))>> 9); // Interpolate between lookup table entries
    int count = Encoder.raw - off_interp;

    /*  Wrap in ENCODER_CPR */
    while (count > ENCODER_CPR)
        count -= ENCODER_CPR;
    while (count < 0)
        count += ENCODER_CPR;
    Encoder.count_in_cpr = count;

    /* Delta count */
    int delta_count           = Encoder.count_in_cpr - Encoder.count_in_cpr_prev;
    Encoder.count_in_cpr_prev = Encoder.count_in_cpr;
    while (delta_count > +ENCODER_CPR_DIV)
        delta_count -= ENCODER_CPR;
    while (delta_count < -ENCODER_CPR_DIV)
        delta_count += ENCODER_CPR;

    /* Add measured delta to encoder count */
    Encoder.shadow_count += delta_count;

    /* Run vel PLL */
    Encoder.pos_cpr_counts += CURRENT_MEASURE_PERIOD * Encoder.vel_estimate_counts;
    float delta_pos_cpr_counts = (float) (Encoder.count_in_cpr - (int) Encoder.pos_cpr_counts);
    while (delta_pos_cpr_counts > +ENCODER_CPR_DIV)
        delta_pos_cpr_counts -= ENCODER_CPR_F;
    while (delta_pos_cpr_counts < -ENCODER_CPR_DIV)
        delta_pos_cpr_counts += ENCODER_CPR_F;
    Encoder.pos_cpr_counts += CURRENT_MEASURE_PERIOD * Encoder.pll_kp * delta_pos_cpr_counts;
    while (Encoder.pos_cpr_counts > ENCODER_CPR)
        Encoder.pos_cpr_counts -= ENCODER_CPR_F;
    while (Encoder.pos_cpr_counts < 0)
        Encoder.pos_cpr_counts += ENCODER_CPR_F;
    Encoder.vel_estimate_counts += CURRENT_MEASURE_PERIOD * Encoder.pll_ki * delta_pos_cpr_counts;

    // align delta-sigma on zero to prevent jitter
    bool snap_to_zero_vel = false;
    if (ABS(Encoder.vel_estimate_counts) < Encoder.snap_threshold) {
        Encoder.vel_estimate_counts = 0.0f;
        snap_to_zero_vel            = true;
    }

    // run encoder count interpolation
    // if we are stopped, make sure we don't randomly drift
    if (snap_to_zero_vel) {
        Encoder.interpolation = 0.5f;
        // reset interpolation if encoder edge comes
    } else if (delta_count > 0) {
        Encoder.interpolation = 0.0f;
    } else if (delta_count < 0) {
        Encoder.interpolation = 1.0f;
    } else {
        // Interpolate (predict) between encoder counts using vel_estimate,
        Encoder.interpolation += CURRENT_MEASURE_PERIOD * Encoder.vel_estimate_counts;
        // don't allow interpolation indicated position outside of [enc, enc+1)
        if (Encoder.interpolation > 1.0f)
            Encoder.interpolation = 1.0f;
        if (Encoder.interpolation < 0.0f)
            Encoder.interpolation = 0.0f;
    }
    float interpolated_enc = Encoder.count_in_cpr - UsrConfig.encoder_offset + Encoder.interpolation;
    while (interpolated_enc > ENCODER_CPR)
        interpolated_enc -= ENCODER_CPR;
    while (interpolated_enc < 0)
        interpolated_enc += ENCODER_CPR;

    float shadow_count_f = Encoder.shadow_count;

    /* Outputs from Encoder for Controller */
    Encoder.pos = (float )shadow_count_f / ENCODER_CPR_F;
    UTILS_LP_MOVING_AVG_APPROX(Encoder.vel, (Encoder.vel_estimate_counts / ENCODER_CPR_F), 5);
    Encoder.phase     = (interpolated_enc * M_2PI * UsrConfig.motor_pole_pairs) / ENCODER_CPR_F;
    Encoder.phase_vel = Encoder.vel * M_2PI * UsrConfig.motor_pole_pairs;
}
