
/*************************************************************************
 ************** E G R E S S   P R O C E S S I N G   *******************
 *************************************************************************/


control Egress(
    /* User */
    inout my_egress_headers_t                          hdr,
    inout my_egress_metadata_t                         meta,
    /* Intrinsic */
    in    egress_intrinsic_metadata_t                  eg_intr_md,
    in    egress_intrinsic_metadata_from_parser_t      eg_prsr_md,
    inout egress_intrinsic_metadata_for_deparser_t     eg_dprsr_md,
    inout egress_intrinsic_metadata_for_output_port_t  eg_oport_md)
{

    /*************************** Counters ***************************/
    /****************************************************************/
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_pkt_global;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_qdepth_1;
    Counter<bit<32>, bit<8>>(1, CounterType_t.PACKETS) cnt_qdepth_larger_1;


    /*************************** Registers ***************************/
    /*****************************************************************/
    // register to control which set of queue depths is used 
    Register<set_control_size, bit<4>>(1, set_index_t.SET_1) reg_queue_depth_set_control;

    // register of queue depths, set 1
    Register<queue_depth_reg_meta, QueueId_t>(NUM_QUEUE_PER_PORT, {0, 0}) reg_queue_depths_1;
    RegisterAction<queue_depth_reg_meta, QueueId_t, void>(reg_queue_depths_1) reg_act_queue_depths_1 = {
        void apply(inout queue_depth_reg_meta cur_queue_depth_meta) {
            cur_queue_depth_meta.queue_depth_sum = cur_queue_depth_meta.queue_depth_sum + (queue_depth_t)meta.cur_queue_depth;
            cur_queue_depth_meta.queue_pkt_count = cur_queue_depth_meta.queue_pkt_count + 1;
        }
    };
    // register of queue depths, set 2
    Register<queue_depth_reg_meta, QueueId_t>(NUM_QUEUE_PER_PORT, {0, 0}) reg_queue_depths_2;
    RegisterAction<queue_depth_reg_meta, QueueId_t, void>(reg_queue_depths_2) reg_act_queue_depths_2 = {
        void apply(inout queue_depth_reg_meta cur_queue_depth_meta) {
            cur_queue_depth_meta.queue_depth_sum = cur_queue_depth_meta.queue_depth_sum + (queue_depth_t)meta.cur_queue_depth;
            cur_queue_depth_meta.queue_pkt_count = cur_queue_depth_meta.queue_pkt_count + 1;
        }
    };
    
    
    
    Register<queue_depth_t, bit<8>>(NUM_QUEUE_PER_PORT, 0) reg_test_1;
    Register<bit<32>, bit<8>>(NUM_QUEUE_PER_PORT, 0) reg_test_2;




    /*************************** Actions ***************************/
    /***************************************************************/
    action act_no_action() {}

    // actions for setting the register of queue depths, set 1  
    action act_update_queue_depth_meta_0_1(){
        reg_act_queue_depths_1.execute(0);
    }
    action act_update_queue_depth_meta_1_1(){
        reg_act_queue_depths_1.execute(1);
    }
    action act_update_queue_depth_meta_2_1(){
        reg_act_queue_depths_1.execute(2);
    }
    action act_update_queue_depth_meta_3_1(){
        reg_act_queue_depths_1.execute(3);
    }
    action act_update_queue_depth_meta_4_1(){
        reg_act_queue_depths_1.execute(4);
    }
    action act_update_queue_depth_meta_5_1(){
        reg_act_queue_depths_1.execute(5);
    }
    action act_update_queue_depth_meta_6_1(){
        reg_act_queue_depths_1.execute(6);
    }
    action act_update_queue_depth_meta_7_1(){
        reg_act_queue_depths_1.execute(7);
    }

    // actions for setting the register of queue depths, set 2  
    action act_update_queue_depth_meta_0_2(){
        reg_act_queue_depths_2.execute(0);
    }
    action act_update_queue_depth_meta_1_2(){
        reg_act_queue_depths_2.execute(1);
    }
    action act_update_queue_depth_meta_2_2(){
        reg_act_queue_depths_2.execute(2);
    }
    action act_update_queue_depth_meta_3_2(){
        reg_act_queue_depths_2.execute(3);
    }
    action act_update_queue_depth_meta_4_2(){
        reg_act_queue_depths_2.execute(4);
    }
    action act_update_queue_depth_meta_5_2(){
        reg_act_queue_depths_2.execute(5);
    }
    action act_update_queue_depth_meta_6_2(){
        reg_act_queue_depths_2.execute(6);
    }
    action act_update_queue_depth_meta_7_2(){
        reg_act_queue_depths_2.execute(7);
    }



    /*************************** Tables ***************************/
    /***************************************************************/
    table tbl_update_queue_depth_meta_1 {
        key = {
            meta.logical_qid: exact;
        }
        actions = {
            act_update_queue_depth_meta_0_1;
            act_update_queue_depth_meta_1_1;
            act_update_queue_depth_meta_2_1;
            act_update_queue_depth_meta_3_1;
            act_update_queue_depth_meta_4_1;
            act_update_queue_depth_meta_5_1;
            act_update_queue_depth_meta_6_1;
            act_update_queue_depth_meta_7_1;
            act_no_action;
        }
        default_action = act_no_action();
        size = 10;
    }

    table tbl_update_queue_depth_meta_2 {
        key = {
            meta.logical_qid: exact;
        }
        actions = {
            act_update_queue_depth_meta_0_2;
            act_update_queue_depth_meta_1_2;
            act_update_queue_depth_meta_2_2;
            act_update_queue_depth_meta_3_2;
            act_update_queue_depth_meta_4_2;
            act_update_queue_depth_meta_5_2;
            act_update_queue_depth_meta_6_2;
            act_update_queue_depth_meta_7_2;
            act_no_action;
        }
        default_action = act_no_action();
        size = 10;
    }




    /*************************** Apply ***************************/
    /*************************************************************/
    apply {
        if (eg_intr_md.egress_port == DST_PORT_FOR_SKETCH) {
            cnt_pkt_global.count(0);
            // eg_intr_md.egress_qid is the physical qid which starts with 0 to 31 (for 4 lanes) or 63 (for 8 lanes)
            meta.logical_qid = eg_intr_md.egress_qid % NUM_QUEUE_PER_PORT;
            // Directly casting eg_intr_md.enq_qdepth to queue_depth_t (which is 32 bits) leads error.
            // It is a workaround that firstly cast it to bit<20> and then cast the result in the corresponding 
            // RegisterAction to queue_depth_t.
            meta.cur_queue_depth = (bit<20>)eg_intr_md.enq_qdepth + 1;
            set_control_size queue_depth_set_index = reg_queue_depth_set_control.read(0);
            if (queue_depth_set_index == set_index_t.SET_1) {
                tbl_update_queue_depth_meta_1.apply();
            } else if (queue_depth_set_index == set_index_t.SET_2) {
                tbl_update_queue_depth_meta_2.apply();
            }

            // debug
            reg_test_1.write(0, (queue_depth_t)meta.cur_queue_depth);
            reg_test_2.write(0, (bit<32>)eg_intr_md.egress_qid);

            if (eg_intr_md.enq_qdepth == 0) {
                cnt_qdepth_1.count(0);
            } else {
                cnt_qdepth_larger_1.count(0);
            }
        }

    }
}
