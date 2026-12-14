FROM almalinux/9-minimal:latest
RUN microdnf update -y
RUN microdnf install -y cmake git gcc wget unzip g++ make

RUN wget https://dim.web.cern.ch/dim_v20r37.zip
RUN unzip -a dim_v20r37.zip
RUN mkdir -p /usr/local/include/dim
RUN cp dim_v20r37/linux/*.so /usr/local/lib/
RUN cp dim_v20r37/linux/*.a /usr/local/lib/
RUN cp dim_v20r37/linux/dns /usr/local/bin/
RUN cp dim_v20r37/dim/* /usr/local/include/dim
RUN chmod +x /usr/local/bin/dns
RUN rm -rf dim_v20r37 dim_v20r37.zip
RUN microdnf clean packages