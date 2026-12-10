FROM emscripten/emsdk:7.0.4

RUN apt-get update
RUN apt-get install -y --no-install-recommends bison libpng-dev pkg-config
RUN rm -rf /var/lib/apt/lists/*

RUN curl -L https://github.com/gbdev/rgbds/archive/v0.9.4.tar.gz | tar xz -C /tmp
RUN make -C /tmp/rgbds-0.9.4 -j"$(nproc)" install
RUN rm -rf /tmp/rgbds-0.9.4
