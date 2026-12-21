import stl_path
from trex.stl.api import *

import argparse, threading, csv


TREX_VERSION = "v3.07"
RE_OUTPUT_PATH = f"/opt/{TREX_VERSION}/outputs/pipesketch_udp_flow_stats.csv"
# RE_OUTPUT_PATH = "output.csv"



def create_tpg_tag_nums(pg_id, num_streams):
    return [pg_id + i for i in range(num_streams)]

def get_tpg_tags(tpg_tag_nums):
    tpg_tags = list()
    for tag in tpg_tag_nums:
        tpg_tags.append(
            {
                "type": "PipeSketch",
                "value": {
                    "tag": tag
                }
            }
        )
    return tpg_tags

def get_streams(num_streams, fsize, flow_rate_pps, tpg_tag_nums):
    if len(tpg_tag_nums) != num_streams:
        raise ValueError(f"The size of tpg_tag_nums must be the same as num_streams")
    
    size = fsize - 42; 
    pad = fsize * 'x'
    
    flow_rank_step = 1

    streams = list()
    for i in range(num_streams):
        # port_num = (i+1) * flow_rank_step
        port_num = (num_streams - i) * flow_rank_step
        pkt_structure = Ether()/IP(src="16.0.0.1", dst="48.0.0.1")/UDP(dport=port_num, sport=port_num) 
        pkt = STLPktBuilder(pkt=pkt_structure/pad)
        streams.append(STLStream(
            packet=pkt, 
            mode=STLTXCont(pps=flow_rate_pps), 
            flow_stats = STLFlowStats(pg_id=tpg_tag_nums[i])))
    return streams



def run(tx_port, rx_port, pg_id, num_streams, fsize, flow_rate_pps, flow_iat):
    
    c = STLClient()
    # prepare streams
    tag_nums = create_tpg_tag_nums(pg_id, num_streams)
    streams = get_streams(num_streams, fsize, flow_rate_pps, tag_nums)
    # monitor flow states
    flow_stats = list()
    stop_event = threading.Event()
    flow_monitor_interval = 1 # collect flow stats every 0.1 second
    def _flow_stats_monitor():
        while not stop_event.is_set():
            global_flow_stats = c.get_pgid_stats()['flow_stats']
            # print(global_flow_stats[1])
            flow_stats_tmp = dict()
            flow_stats_tmp["timestamp_ns"] = time.monotonic_ns()
            for tag_num in tag_nums:
                #flow_stats_tmp[f"flow_{tag_num}_tx_pkts"] = global_flow_stats[tag_num]["tx_pkts"][tx_port]
                #flow_stats_tmp[f"flow_{tag_num}_rx_pkts"] = global_flow_stats[tag_num]["rx_pkts"][rx_port]
                
                # flow_stats_tmp[f"flow_{tag_num}_tx_pps"] = global_flow_stats[tag_num]["tx_pps"][tx_port]
                # flow_stats_tmp[f"flow_{tag_num}_tx_bps"] = global_flow_stats[tag_num]["tx_bps"][tx_port] / (10**9)
                # flow_stats_tmp[f"flow_{tag_num}_tx_bps_l1"] = global_flow_stats[tag_num]["tx_bps_l1"][tx_port]  / (10**9)
                
                # flow_stats_tmp[f"flow_{tag_num}_rx_pps"] = global_flow_stats[tag_num]["rx_pps"][rx_port]
                # flow_stats_tmp[f"flow_{tag_num}_rx_bps"] = global_flow_stats[tag_num]["rx_bps"][rx_port] / (10**9)
                flow_stats_tmp[f"flow_{tag_num}_rx_bps_l1"] = global_flow_stats[tag_num]["rx_bps_l1"][rx_port] / (10**9)
            flow_stats.append(flow_stats_tmp)
            time.sleep(flow_monitor_interval)

    def _write_to_csv():
        with open(RE_OUTPUT_PATH, "w", newline="", encoding="utf-8") as f:
            writer = csv.DictWriter(f, fieldnames=flow_stats[0].keys())
            writer.writeheader()
            writer.writerows(flow_stats)

    # send flows
    try:  
        c.connect()
        c.reset(ports=[tx_port, rx_port])
        
        stream_ids = []
        stream_ids_read = c.add_streams(streams, ports=[tx_port])
        
        if isinstance(stream_ids_read, int):
            stream_ids.append(stream_ids_read)
        else:
            stream_ids = stream_ids_read
        print(stream_ids)
        # Start all flows together.
        c.start(ports=[tx_port], force=True)
        c.pause(tx_port)

        thd_monitor = threading.Thread(target=_flow_stats_monitor, daemon=True)
        thd_monitor.start()
        for tag_num in tag_nums:
            c.resume_streams(tx_port, [tag_num])
            time.sleep(flow_iat)
        time.sleep(flow_iat)
                
        # c.wait_on_traffic(ports=[tx_port])


    except STLError as e:
        print(e)
    finally:
        c.disconnect()
        stop_event.set()
        thd_monitor.join()
        _write_to_csv()



def parser(argv=None):
    parser = argparse.ArgumentParser(description='Argparser for {}'.format(os.path.basename(__file__)), 
                                        formatter_class=argparse.ArgumentDefaultsHelpFormatter)
    parser.add_argument('--fsize',
                        type = int,
                        default = 500,
                        help="define the packet's length in the stream.")
    parser.add_argument('--pg_id',
                        type = int,
                        default = 1,
                        help="define the packet group id (pg_id).")
    parser.add_argument('--num_streams',
                        type = int,
                        default = 10,
                        help="define the number of streams.")
    parser.add_argument('--flow_rate_pps',
                        type = int,
                        default = 100000,
                        help="define the flow rate.")
    parser.add_argument('--flow_iat',
                        type = int,
                        default = 10,
                        help="define the flow creation interval.")
    args = parser.parse_args(argv)
    return vars(args)

def main():
    args = parser()
    run(tx_port=0, 
        rx_port=1, 
        pg_id=args["pg_id"], 
        num_streams=args["num_streams"], 
        fsize=args["fsize"], 
        flow_rate_pps=args["flow_rate_pps"],
        flow_iat=args["flow_iat"])


if __name__ == "__main__":
    main()