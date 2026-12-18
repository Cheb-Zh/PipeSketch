FROM ubuntu:22.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y \
    g++ cmake ninja-build python3 python3-pip git \
    && rm -rf /var/lib/apt/lists/*
# pinned, so a rebuild gives the same figures
RUN pip3 install matplotlib==3.10.9 numpy==2.2.6 pandas==2.3.3


COPY ns-3/ /opt/simulation/ns-3/
RUN cd /opt/simulation/ns-3 \
    && ./ns3 configure --build-profile=optimized --enable-examples \
    && ./ns3 build

COPY schemes/ /opt/simulation/schemes/
COPY evaluation_scripts/ /opt/simulation/evaluation_scripts/
COPY experiments/ /opt/simulation/experiments/
COPY run_all.sh evaluate_all.sh /opt/simulation/

RUN find /opt/simulation/schemes /opt/simulation/experiments -name "*.sh" -exec chmod +x {} + \
    && chmod +x /opt/simulation/run_all.sh /opt/simulation/evaluate_all.sh
WORKDIR /opt/simulation
