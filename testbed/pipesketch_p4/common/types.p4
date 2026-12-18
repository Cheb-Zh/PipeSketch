/*************************************************************************
 ************* C O N S T A N T S    A N D   T Y P E S  *******************
**************************************************************************/
typedef bit<48> mac_addr_t;
typedef bit<32> ipv4_addr_t;
typedef bit<16> port_number_t;

enum bit<16> ether_type_t {
    IPV4 = 0x0800,
    ARP  = 0x0806,
    TPID = 0x8100,
    IPV6 = 0x86DD,
    MPLS = 0x8847,
    PIPESKETCH = 0x6666,
}

enum bit<8> ip_proto_t {
    TCP = 0x06,
    UDP = 0x11
}

/************************ Changable Types ************************/
/*****************************************************************/
// The optimal segment size varies dependong on the bit width of the data value for quantile estimation  

#define DATA_VALUE_WIDTH 32
#define DATA_VALUE_WIDTH_PLUS_ONE 33
#define DATA_VALUE_WIDTH_MIN_ONE 31

// #define DATA_VALUE_WIDTH 64
// #define DATA_VALUE_WIDTH_PLUS_ONE 65
// #define DATA_VALUE_WIDTH_MIN_ONE 63

typedef bit<DATA_VALUE_WIDTH> data_value_size_t;


/************ factor A, fractional-bit size, num of buckets ************/
/*
  N     A     accuracy      f     positive_buckets (add one more for zero)
  32    32    0.01          6     1025
  32    64    0.005         7     2049
  32    256   0.001         9     8193
  32    4096  0.00085       13    131073

  64    32    0.01          6     2049  
  64    64    0.005         7     4097  
  64    256   0.001         9     16385
*/
#define FACTOR_A_VALUE 32
#define FRACTIONAL_BIT_WIDTH 6
typedef bit<FRACTIONAL_BIT_WIDTH> fractional_bit_size_t;
#define BUCKET_NUM 1026 // positive indices 0..1024, dedicated zero index 1025

/************************ Constants ************************/
/***********************************************************/
// DDSketch related constants
#define BUCKET_INDEX_WIDTH 16
typedef bit<BUCKET_INDEX_WIDTH> bucket_index_size_t;
 
#define BUCKET_INDEX_OFFSET_LOOKUP_TABLE_SIZE 1 << FRACTIONAL_BIT_WIDTH

#define SET_CONTROL_WIDTH 8
typedef bit<SET_CONTROL_WIDTH> set_control_size;


enum set_control_size set_index_t {
  SET_1 = 0,
  SET_2 = 1,
}

// Priority queuing related constants
#define FLAG_WIDTH 1
typedef bit<FLAG_WIDTH> flag_t;
#define NUM_QUEUE_PER_PORT 8


// Tofino related constants
#define NUM_PORT_WIDTH 16
typedef bit<NUM_PORT_WIDTH> num_port_t;
#define NUM_DEVPORT 132

#define QUEUE_DEPTH_WIDTH 32
typedef bit<QUEUE_DEPTH_WIDTH> queue_depth_t;
#define QUEUE_PKT_COUNT_WIDTH 32
typedef bit<QUEUE_PKT_COUNT_WIDTH> queue_pkt_count_t;



// const PortId_t DST_PORT_FOR_SKETCH = 20; // Experiment on 100G server 
const PortId_t DST_PORT_FOR_SKETCH = 13; // Experiment on 10G server

const MirrorType_t MIRROR_TYPE_I2E = 1;
const MirrorType_t MIRROR_TYPE_E2E = 2;

const MirrorId_t MIRROR_SESSION_ID_MONITOR = 200;
const PortId_t MIRROR_OUT_PORT = 64;

typedef bit<32> pkt_type_t;
const pkt_type_t PKT_NORMAL = 1;
const pkt_type_t PKT_MIRROR = 2;

const QueueId_t QUEUE_ID_NORMAL_DEFAULT = 0;



/* Table Sizes */
/*
 * We use C preprocessor here so that we can easily overwrite
 * these constants from the command line
 */
#ifndef IPV4_HOST_SIZE
  #define IPV4_HOST_SIZE 65536
#endif

#ifndef IPV4_LPM_SIZE
  #define IPV4_LPM_SIZE 12288
#endif

const int IPV4_HOST_TABLE_SIZE = IPV4_HOST_SIZE;
const int IPV4_LPM_TABLE_SIZE  = IPV4_LPM_SIZE;


