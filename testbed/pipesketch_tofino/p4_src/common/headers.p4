/*************************************************************************
 ***********************  H E A D E R S  *********************************
 *************************************************************************/

/*  Define all the headers the program will recognize             */
/*  The actual sets of headers processed by each gress can differ */

/* Standard ethernet header */
header ethernet_h {
    mac_addr_t   dst_addr;
    mac_addr_t   src_addr;
    ether_type_t ether_type;
}

header ipv4_h {
    bit<4>       version;
    bit<4>       ihl;
    bit<8>       diffserv;
    bit<16>      total_len;
    bit<16>      identification;
    bit<3>       flags;
    bit<13>      frag_offset;
    bit<8>       ttl;
    bit<8>       protocol;
    bit<16>      hdr_checksum;
    ipv4_addr_t  src_addr;
    ipv4_addr_t  dst_addr;
}

header tcp_h {
	port_number_t   src_port;
	port_number_t   dst_port;
	bit<32>         seq_no;
	bit<32>         ack_no;
	bit<4>          data_offset;
	bit<4>          res;
	bit<8>          flags;
	bit<16>         window;
	bit<16>         checksum;
	bit<16>         urgent_ptr;
}

header udp_h {
	port_number_t   src_port;
	port_number_t   dst_port;
	bit<16>         len;
	bit<16>         checksum;
}

// header test_h {
//     bit<32> test_pkt_prio;
// }


/***********************  H E A D E R S  ************************/

struct my_ingress_headers_t {
    ethernet_h      ethernet;
    ipv4_h          ipv4;
    tcp_h           tcp;
    udp_h           udp;
    // test_h          test;
}

/******  G L O B A L   I N G R E S S   M E T A D A T A  *********/
struct threshold_set_t {
    data_value_size_t       residual_value_threshold_1;
    // data_value_size_t       residual_value_threshold_2;
    // data_value_size_t       residual_value_threshold_3;
}

struct cmp_results_t {
    data_value_size_t       cmp_result_1;
    bit<1>                  cmp_result_1_msb;
}

struct enqueue_flags_t {
    flag_t enqueue_0;
    flag_t enqueue_1;
    flag_t enqueue_2;
    flag_t enqueue_3;
    flag_t enqueue_4;
    flag_t enqueue_5;
    flag_t enqueue_6;
    flag_t enqueue_7;
}



struct my_ingress_metadata_t {
    data_value_size_t       data_value;
    // metadata for ddsketch
    bucket_index_size_t     mssb_position;
    bucket_index_size_t     bucket_index_base;
    bucket_index_size_t     bucket_index_offset;
    bucket_index_size_t     bucket_index_tmp;
    bucket_index_size_t     bucket_index;
    fractional_bit_size_t   fractional_value;
    data_value_size_t       residual_value;
    data_value_size_t       residual_value_to_cmp;
    threshold_set_t         threshold_set;    
    cmp_results_t           cmp_results;
    // metadata for priority queuing
    flag_t                  prio_valid;
    enqueue_flags_t         enqueue_flags;
}
