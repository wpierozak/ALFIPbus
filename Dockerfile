# Stage 1: Build environment (AlmaLinux 9 + toolchain + DIM)
FROM almalinux/9-minimal:latest AS env

RUN microdnf update -y \
    && microdnf install -y cmake git gcc g++ make wget unzip \
    && microdnf clean all

RUN wget -q https://dim.web.cern.ch/dim_v20r37.zip \
    && unzip -q -a dim_v20r37.zip \
    && mkdir -p /usr/local/include/dim \
    && cp dim_v20r37/linux/*.so /usr/local/lib/ \
    && cp dim_v20r37/linux/*.a /usr/local/lib/ \
    && cp dim_v20r37/linux/dns /usr/local/bin/ \
    && cp dim_v20r37/dim/* /usr/local/include/dim/ \
    && chmod +x /usr/local/bin/dns \
    && rm -rf dim_v20r37 dim_v20r37.zip \
    && echo "/usr/local/lib" > /etc/ld.so.conf.d/local.conf \
    && ldconfig

# Stage 2: Build and install AlfIPbus
FROM env AS builder

WORKDIR /ALFIPbus
COPY . .

RUN if [ -d .git ]; then \
        git config --global --add safe.directory /ALFIPbus \
        && git submodule update --init --recursive; \
    fi

RUN cmake -S /ALFIPbus -B /build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /build -j"$(nproc)" \
    && cmake --install /build \
    && ldconfig

# Stage 3: Minimal runtime image
FROM almalinux/9-minimal:latest AS runtime

RUN microdnf install -y libstdc++ \
    && microdnf clean all

COPY --from=builder /usr/local/bin/AlfIPbus /usr/local/bin/dns /usr/local/bin/
COPY --from=builder /usr/local/lib/libdim.so* /usr/local/lib/libDimRpcParallel.so* /usr/local/lib/

RUN echo "/usr/local/lib" > /etc/ld.so.conf.d/local.conf \
    && ldconfig

ENTRYPOINT ["/usr/local/bin/AlfIPbus"]
