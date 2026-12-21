from trex.astf.api import *
import argparse

TCP_NEWRENO = 0
TCP_CUBIC = 1

class Prof1():
    def __init__(self):
        pass

    def create_profile(self, flow_num, size, loop, mss, win):
        info = ASTFGlobalInfo()
        info.tcp.cc_algo = TCP_CUBIC
        # info.tcp.cc_algo = TCP_NEWRENO
        info.tcp.mss = mss
        info.tcp.initwnd = 2  
        info.tcp.rxbufsize = win*1000 
        info.tcp.txbufsize = win*1000
        
        
        chunk = "*" * size * 1000
        chunk_size = len(chunk)
        templates = list()
        def _create_template(index):
            # build template            
            prog_c = ASTFProgram()
            # prog_c.delay(1)
            # prog_c.send(b"hello")
            prog_c.set_var("cnt", loop)
            prog_c.set_label("a:")
            prog_c.send(chunk)
            prog_c.jmp_nz("cnt", "a:")

            prog_s = ASTFProgram()
            prog_s.recv(chunk_size * loop)
            
            # ip generator
            ip_part_1 = index // 256
            ip_part_2 = index % 256
            ip_gen_c = ASTFIPGenDist(ip_range=[f"16.0.{ip_part_1}.{ip_part_2}", f"16.0.{ip_part_1}.{ip_part_2}"], distribution="seq")
            ip_gen_s = ASTFIPGenDist(ip_range=[f"48.0.{ip_part_1}.{ip_part_2}", f"48.0.{ip_part_1}.{ip_part_2}"], distribution="seq")
            ip_gen = ASTFIPGen(glob=ASTFIPGenGlobal(ip_offset="1.0.0.0"),
                            dist_client=ip_gen_c,
                            dist_server=ip_gen_s)
            # template
            # server_port = index * 100
            server_port = index
            temp_c = ASTFTCPClientTemplate(program=prog_c,  ip_gen=ip_gen, port=server_port, limit=1)
            assoc = ASTFAssociationRule(port=server_port)
            temp_s = ASTFTCPServerTemplate(program=prog_s, assoc=assoc)
            template = ASTFTemplate(client_template=temp_c, server_template=temp_s)
            templates.append(template)

        flow_index_list = list(range(1, flow_num+1))
        for index in flow_index_list:
            _create_template(index)

        # profile
        ip_part_1 = flow_num // 256
        ip_part_2 = 255
        ip_gen_c = ASTFIPGenDist(ip_range=[f"16.0.0.0", f"16.0.{ip_part_1}.{ip_part_2}"], distribution="seq")
        ip_gen_s = ASTFIPGenDist(ip_range=[f"48.0.0.0", f"48.0.{ip_part_1}.{ip_part_2}"], distribution="seq")
        ip_gen = ASTFIPGen(glob=ASTFIPGenGlobal(ip_offset="1.0.0.0"),
                        dist_client=ip_gen_c,
                        dist_server=ip_gen_s)
        
        profile = ASTFProfile(default_ip_gen=ip_gen, 
                              templates=templates,
                              default_c_glob_info=info,
                              default_s_glob_info=info)
        return profile



    def get_profile(self, tunables, **kwargs):
        parser = argparse.ArgumentParser(description='Argparser for {}'.format(os.path.basename(__file__)),
                                         formatter_class=argparse.ArgumentDefaultsHelpFormatter)
        parser.add_argument('--flow_num',
                            type=int,
                            default=100,
                            help='number of TCP flows.')
        parser.add_argument('--size',
                            type=int,
                            default=100,
                            help='size is in KB for each chuck in the loop')
        parser.add_argument('--loop',
                            type=int,
                            default=10,
                            help='how many chunks to download.')
        parser.add_argument('--win',
                            type=int,
                            default=64,
                            help='win: in KB, the maximum window size. make it big for BDP')
        parser.add_argument('--mss',
                            type=int,
                            default=1460,
                            help='the mss of the traffic.')
        args = parser.parse_args(tunables)

        flow_num = args.flow_num
        size = args.size
        loop = args.loop
        if loop < 2:
            loop = 2
        mss = args.mss
        assert mss > 0, "mss must be greater than 0"
        win = args.win
        return self.create_profile(flow_num, size, loop, mss, win)
    

def register():
    return Prof1()