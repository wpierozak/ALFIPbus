FROM alf-ipbus-env

WORKDIR /ALFIPbus
COPY . .

RUN git config --global --add safe.directory /ALFIPbus \
    && git submodule update --init --recursive

RUN cmake -S /ALFIPbus -B /build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /build -j"$(nproc)" \
    && cmake --install /build

