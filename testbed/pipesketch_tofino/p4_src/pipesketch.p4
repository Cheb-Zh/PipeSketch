

/* -*- P4_16 -*- */

#include <core.p4>
#include <tna.p4>

#include "./common/types.p4"
#include "./common/headers.p4"
#include "./common/ingress_parser.p4"
#include "./common/ingress_deparser.p4"
#include "./common/egress_parser.p4"
#include "./common/egress_deparser.p4"

#include "egress_pipeline.p4"

/**********************************************************************
    - DDSketch is deployed in ingress pipeline
    - Current application: approximation of priority queuing
    
    This version has the following configuration
    - bit width of input values: 32
    - error bound: 1
**********************************************************************/



/*************************************************************************
 **************  I N G R E S S   P R O C E S S I N G   *******************
 *************************************************************************/




/***************** M A T C H - A C T I O N  *********************/

control Ingress(
    /* User */
    inout my_ingress_headers_t                       hdr,
    inout my_ingress_metadata_t                      meta,
    /* Intrinsic */
    in    ingress_intrinsic_metadata_t               ig_intr_md,
    in    ingress_intrinsic_metadata_from_parser_t   ig_prsr_md,
    inout ingress_intrinsic_metadata_for_deparser_t  ig_dprsr_md,
    inout ingress_intrinsic_metadata_for_tm_t        ig_tm_md)
{

    /*************************** Counters ***************************/
    /****************************************************************/
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_pkt_global;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_pkt_mirror;

    Counter<bit<32>, bit<16>>(BUCKET_NUM, CounterType_t.PACKETS) cnt_bucket_set_1;
    Counter<bit<32>, bit<16>>(BUCKET_NUM, CounterType_t.PACKETS) cnt_bucket_set_2;

    // Debug counters
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_test_1;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_test_2;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_test_3;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_test_4;




    /*************************** Registers ***************************/
    /*****************************************************************/
    // register to control which bucket set is used 
    Register<set_control_size, bit<4>>(1, set_index_t.SET_1) reg_bucket_set_control;

    // register to control which queue bound set is used 
    Register<set_control_size, bit<4>>(1, set_index_t.SET_1) reg_queue_bound_set_control;


    /*************************** Queue Bounds ***************************/
    // queue 0 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_0_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_0_1) reg_act_bound_0_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_0_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_0_2) reg_act_bound_0_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };

    // queue 1 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_1_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_1_1) reg_act_bound_1_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_1_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_1_2) reg_act_bound_1_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };

    // queue 2 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_2_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_2_1) reg_act_bound_2_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_2_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_2_2) reg_act_bound_2_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };

    // queue 3 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_3_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_3_1) reg_act_bound_3_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_3_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_3_2) reg_act_bound_3_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };

    // queue 4 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_4_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_4_1) reg_act_bound_4_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_4_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_4_2) reg_act_bound_4_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };

    // queue 5 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_5_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_5_1) reg_act_bound_5_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_5_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_5_2) reg_act_bound_5_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    
    // queue 6 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_6_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_6_1) reg_act_bound_6_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_6_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_6_2) reg_act_bound_6_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    
    // queue 7 - bound check
    // set 1
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_7_1;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_7_1) reg_act_bound_7_1_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };
    // set 2
    Register<data_value_size_t, num_port_t>(NUM_DEVPORT, 0) reg_bound_7_2;
    RegisterAction<data_value_size_t, num_port_t, flag_t>(reg_bound_7_2) reg_act_bound_7_2_check = {
        void apply(inout data_value_size_t cur_bound, out flag_t out_enqueue) {
            if (meta.data_value < cur_bound) {
                out_enqueue = 0;
            } else {
                out_enqueue = 1;
            }
        }
    };




    // Debug registers
    Register<data_value_size_t, bit<16>>(1000) reg_data_value;
    Register<bit<16>, bit<16>>(1, 0) reg_data_value_index;
    RegisterAction<bit<16>, bit<16>, bit<16>>(reg_data_value_index) reg_act_data_value_index = {
        void apply(inout bit<16> cur_val, out bit<16> re_val) {
            re_val = cur_val;
            cur_val = cur_val + 1;
        }
    };


    Register<bit<32>, bit<8>>(1) reg_test_1;
    Register<bit<32>, bit<8>>(1) reg_test_2;
    Register<bit<32>, bit<8>>(1) reg_test_3;
    Register<bit<32>, bit<8>>(1) reg_test_4;
    Register<bit<32>, bit<8>>(1) reg_test_5;
    Register<bit<32>, bit<8>>(1) reg_test_6;
    Register<bit<32>, bit<8>>(1) reg_test_7;
    Register<bit<32>, bit<8>>(1) reg_test_8;





    /*************************** Actions ***************************/
    /***************************************************************/
    action act_no_action() {

    }
    
    action act_send(PortId_t port) {
        ig_tm_md.ucast_egress_port = port;
    }

    action act_drop() {
        ig_dprsr_md.drop_ctl = 1;
    }


    /*************************** Actions for MSB search ***************************/
    action act_set_mssb_position(bucket_index_size_t mssb_position) {
        meta.mssb_position = mssb_position;
    }

    
    /*************************** Actions for setting fractional and residual bits ***************************/
    action act_set_fractional_residual_bits_31() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[30:30-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 31 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_30() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[29:29-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 30 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_29() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[28:28-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 29 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_28() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[27:27-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 28 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_27() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[26:26-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 27 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_26() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[25:25-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 26 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_25() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[24:24-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 25 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_24() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[23:23-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 24 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_23() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[22:22-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 23 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_22() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[21:21-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 22 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_21() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[20:20-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 21 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_20() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[19:19-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 20 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_19() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[18:18-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 19 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_18() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[17:17-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 18 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_17() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[16:16-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 17 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_16() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[15:15-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 16 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_15() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[14:14-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 15 + FRACTIONAL_BIT_WIDTH);
    }

    /************* A=4096, f=13 *************/
    // action act_set_fractional_residual_bits_14() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[13:13-FRACTIONAL_BIT_WIDTH+1];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_13() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[12:0];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_12() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[11:0];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_11() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[10:0];
    //     meta.residual_value = 0;
    // }


    /************* A=32, f=6 / A=256, f=9 *************/
    action act_set_fractional_residual_bits_14() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[13:13-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 14 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_13() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[12:12-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 13 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_12() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[11:11-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 12 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_11() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[10:10-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 11 + FRACTIONAL_BIT_WIDTH);
    }

    // /************* A=256, f=9 / A=4096, f=13 *************/
    // action act_set_fractional_residual_bits_10() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[9:9-FRACTIONAL_BIT_WIDTH+1];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_9() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[8:0];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_8() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[7:0];
    //     meta.residual_value = 0;
    // }
    // action act_set_fractional_residual_bits_7() {
    //     meta.fractional_value = (fractional_bit_size_t)meta.data_value[6:0];
    //     meta.residual_value   = 0;
    // }

    /************* A=32, f=6 *************/
    action act_set_fractional_residual_bits_10() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[9:9-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 10 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_9() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[8:8-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 9 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_8() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[7:7-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 8 + FRACTIONAL_BIT_WIDTH);
    }
    action act_set_fractional_residual_bits_7() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[6:6-FRACTIONAL_BIT_WIDTH+1];
        meta.residual_value = meta.data_value << (DATA_VALUE_WIDTH - 7 + FRACTIONAL_BIT_WIDTH);
    }


    action act_set_fractional_residual_bits_6() {
        meta.fractional_value = (fractional_bit_size_t)meta.data_value[5:0];
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_5() {
        meta.fractional_value = ((fractional_bit_size_t)meta.data_value[4:0]) << (FRACTIONAL_BIT_WIDTH - 5);
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_4() {
        meta.fractional_value = ((fractional_bit_size_t)meta.data_value[3:0]) << (FRACTIONAL_BIT_WIDTH - 4);
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_3() {
        meta.fractional_value = ((fractional_bit_size_t)meta.data_value[2:0]) << (FRACTIONAL_BIT_WIDTH - 3);
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_2() {
        meta.fractional_value = ((fractional_bit_size_t)meta.data_value[1:0]) << (FRACTIONAL_BIT_WIDTH - 2);
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_1() {
        meta.fractional_value = ((fractional_bit_size_t)meta.data_value[0:0]) << (FRACTIONAL_BIT_WIDTH - 1);
        meta.residual_value   = 0;
    }
    action act_set_fractional_residual_bits_0() {
        meta.fractional_value = (fractional_bit_size_t)0;
        meta.residual_value   = 0;
    }


    /*************************** Actions for bucket index computation ***************************/
    action act_set_bucket_index_base() {
        meta.bucket_index_base = FACTOR_A_VALUE * meta.mssb_position;
    }

    action act_set_bucket_index_offset(bucket_index_size_t bucket_index_offset, data_value_size_t residual_value_threshold) {
        meta.bucket_index_offset = bucket_index_offset;
        meta.threshold_set.residual_value_threshold_1 = residual_value_threshold;
    }

    action act_compare_residual_bits_and_threshold() {
        meta.cmp_results.cmp_result_1 = meta.residual_value_to_cmp - meta.threshold_set.residual_value_threshold_1;
        meta.cmp_results.cmp_result_1_msb = meta.cmp_results.cmp_result_1[DATA_VALUE_WIDTH_MIN_ONE:DATA_VALUE_WIDTH_MIN_ONE];
    }

    action act_compute_bucket_tmp() {
        meta.bucket_index_tmp = meta.bucket_index_base + meta.bucket_index_offset;
    }

    /*************************** Actions for priority queuing ***************************/
    action act_set_meta_prio_tcp() {
        meta.prio_valid = 1;
        meta.data_value = (data_value_size_t)hdr.tcp.dst_port;
    }
    action act_set_meta_prio_udp() {
        meta.prio_valid = 1;
        meta.data_value = (data_value_size_t)hdr.udp.dst_port;
    }

    action act_set_qid(QueueId_t qid) {
        ig_tm_md.qid = qid;
    }


    /*************************** Tables ***************************/
    /***************************************************************/

    /*************************** tables for DDSketch ***************************/
    table tbl_mssb_position {
        key = {
            meta.data_value: lpm;
        }
        actions = {
            act_set_mssb_position;
            act_no_action;
        }
        default_action = act_no_action;
        size = DATA_VALUE_WIDTH;
    }

    table tbl_set_fractional_residual_bits_step_1 {
        key = {
            meta.mssb_position: exact;
        }
        actions = {
            act_set_fractional_residual_bits_31;
            act_set_fractional_residual_bits_30;
            act_set_fractional_residual_bits_29;
            act_set_fractional_residual_bits_28;
            act_set_fractional_residual_bits_27;
            act_set_fractional_residual_bits_26;
            act_set_fractional_residual_bits_25;
            act_set_fractional_residual_bits_24;
            act_set_fractional_residual_bits_23;
            act_set_fractional_residual_bits_22;
            act_set_fractional_residual_bits_21;
            act_set_fractional_residual_bits_20;
            act_set_fractional_residual_bits_19;
            act_set_fractional_residual_bits_18;
            act_set_fractional_residual_bits_17;
            act_set_fractional_residual_bits_16;
            act_set_fractional_residual_bits_15;
            act_set_fractional_residual_bits_14;
            act_set_fractional_residual_bits_13;
            act_set_fractional_residual_bits_12;
            act_set_fractional_residual_bits_11;
            act_set_fractional_residual_bits_10;
            act_set_fractional_residual_bits_9;
            act_set_fractional_residual_bits_8;
            act_set_fractional_residual_bits_7;
            act_set_fractional_residual_bits_6;
            act_set_fractional_residual_bits_5;
            act_set_fractional_residual_bits_4;
            act_set_fractional_residual_bits_3;
            act_set_fractional_residual_bits_2;
            act_set_fractional_residual_bits_1;
            act_set_fractional_residual_bits_0;
            act_no_action;
        }
        default_action = act_no_action;
        size = DATA_VALUE_WIDTH_PLUS_ONE;
    }

    table tbl_bucket_index_offset {
        key = {
            meta.fractional_value: exact;
        }
        actions = {
            act_set_bucket_index_offset;
            act_no_action;
        }
        default_action = act_no_action;
        size = BUCKET_INDEX_OFFSET_LOOKUP_TABLE_SIZE;
    }

    /*************************** tables for priority queuing  ***************************/

    table tbl_check_tcp_prio_valid {
        key = {
            hdr.ipv4.src_addr: lpm;
            hdr.tcp.flags: exact;
        }
        actions = {
            act_set_meta_prio_tcp;
            act_no_action;
        }
        default_action = act_no_action;
        size = 10;
    }

    table tbl_set_qid {
        key = {
            meta.enqueue_flags.enqueue_0: exact;
            meta.enqueue_flags.enqueue_1: exact;
            meta.enqueue_flags.enqueue_2: exact;
            meta.enqueue_flags.enqueue_3: exact;
            meta.enqueue_flags.enqueue_4: exact;
            meta.enqueue_flags.enqueue_5: exact;
            meta.enqueue_flags.enqueue_6: exact;
            meta.enqueue_flags.enqueue_7: exact;
        }
        actions = {
            act_set_qid;
            act_no_action;
        }
        default_action = act_set_qid(QUEUE_ID_NORMAL_DEFAULT);
        size = NUM_QUEUE_PER_PORT;
    }



    /*************************** table for forwarding ***************************/
    table tbl_l1_forward {
        key = { 
            ig_intr_md.ingress_port: exact;
        }
        actions = {
            act_send;
            act_no_action;
        }
        default_action = act_no_action;
        size = 128;
    }


    /*************************** Apply ***************************/
    /*************************************************************/
    apply {
        tbl_l1_forward.apply();
        // check whether the packet carries priority value based on IP source address and TCP flags
        // In Trex, all source are 16.0.0.0/8, and destination IPs are 48.0.0.0/8
        // Only the packets from source carrying payload data (except the first payload one due to piggyback) 
        // are treated as packet carrying priority. Other TCP control packets are enqueued in the 
        // highest-priority queue (i.e., queue 0) to avoid delay them causing timeout.
        if (hdr.tcp.isValid()) {
            tbl_check_tcp_prio_valid.apply();
        } 
        else if (hdr.udp.isValid()) {
            // Currently, all UDP packets carry the priority value
            act_set_meta_prio_udp();
        }

        // // TEST
        // meta.prio_valid = 1;
        // meta.data_value = hdr.test.test_pkt_prio;

        // only do quantile sketch for packets targeting the destination port of the experiments
        if (ig_tm_md.ucast_egress_port == DST_PORT_FOR_SKETCH) {
            /*************************** compute qid ***************************/
            if (meta.prio_valid == 1) {
                set_control_size queue_bound_set_id = reg_queue_bound_set_control.read(0);
                if (queue_bound_set_id == set_index_t.SET_1) {
                    meta.enqueue_flags.enqueue_0 = reg_act_bound_0_1_check.execute(0);
                    meta.enqueue_flags.enqueue_1 = reg_act_bound_1_1_check.execute(0);
                    meta.enqueue_flags.enqueue_2 = reg_act_bound_2_1_check.execute(0);
                    meta.enqueue_flags.enqueue_3 = reg_act_bound_3_1_check.execute(0);
                    meta.enqueue_flags.enqueue_4 = reg_act_bound_4_1_check.execute(0);
                    meta.enqueue_flags.enqueue_5 = reg_act_bound_5_1_check.execute(0);
                    meta.enqueue_flags.enqueue_6 = reg_act_bound_6_1_check.execute(0);
                    meta.enqueue_flags.enqueue_7 = reg_act_bound_7_1_check.execute(0);
                } else if (queue_bound_set_id == set_index_t.SET_2) {
                    meta.enqueue_flags.enqueue_0 = reg_act_bound_0_2_check.execute(0);
                    meta.enqueue_flags.enqueue_1 = reg_act_bound_1_2_check.execute(0);
                    meta.enqueue_flags.enqueue_2 = reg_act_bound_2_2_check.execute(0);
                    meta.enqueue_flags.enqueue_3 = reg_act_bound_3_2_check.execute(0);
                    meta.enqueue_flags.enqueue_4 = reg_act_bound_4_2_check.execute(0);
                    meta.enqueue_flags.enqueue_5 = reg_act_bound_5_2_check.execute(0);
                    meta.enqueue_flags.enqueue_6 = reg_act_bound_6_2_check.execute(0);
                    meta.enqueue_flags.enqueue_7 = reg_act_bound_7_2_check.execute(0);            
                }
                tbl_set_qid.apply();
            }

            /*************************** ddsketch ***************************/
            // handle the special case: Bucket with the highest index is used to count up data_value = 0
            if (meta.data_value == 0) {
                meta.bucket_index = BUCKET_NUM - 1;
            } else {
                cnt_pkt_global.count(0); // debug

                tbl_mssb_position.apply();
                act_set_bucket_index_base();
                tbl_set_fractional_residual_bits_step_1.apply();
                tbl_bucket_index_offset.apply();
                act_compute_bucket_tmp();
                // check the residual bits and the threshold
                // Note: the residual value must be right-shifted by additional FRACTIONAL_BIT_WIDTH bits because
                // the extracted residual bits were previously left-shifted by FRACTIONAL_BIT_WIDTH to remove fractional bits.
                // Further right-shift the residual value by one bit to obtain the sign bit after the subtraction.
                meta.residual_value_to_cmp = meta.residual_value >> (FRACTIONAL_BIT_WIDTH + 1);
                act_compare_residual_bits_and_threshold();
                if (meta.cmp_results.cmp_result_1_msb == 0) {
                    meta.bucket_index = meta.bucket_index_tmp + 1;
                } else {
                    meta.bucket_index = meta.bucket_index_tmp;
                }
            }
            set_control_size bucket_set_id = reg_bucket_set_control.read(0);
            if (bucket_set_id == set_index_t.SET_1) {
                cnt_bucket_set_1.count(meta.bucket_index);
            } else if (bucket_set_id == set_index_t.SET_2) {
                cnt_bucket_set_2.count(meta.bucket_index);
            }
            
        } 

    }
}



/************ F I N A L   P A C K A G E ******************************/
Pipeline(
    IngressParser(),
    Ingress(),
    IngressDeparser(),
    EgressParser(),
    Egress(),
    EgressDeparser()
) pipe;

Switch(pipe) main;