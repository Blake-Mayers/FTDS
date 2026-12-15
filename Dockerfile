FROM ubuntu@sha256:b000e69a50ff940390233025e7a337fb8469b509e2334fa4d018ac30f3e18cdb
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
&& apt-get install -y build-essential libssl-dev ncurses-bin nano vim \
&& mkdir -p /home/test/working

COPY ./example /opt/example
COPY ./main.cpp /home/test/working

RUN g++ /home/test/working/main.cpp -o /home/test/working/ftds -std=c++17 -lcrypto

WORKDIR /home/test/working

CMD ["bash", "-c", "cp -r /opt/example/. /home/test/working/ && exec bash"]