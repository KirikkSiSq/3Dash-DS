FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends gcc-arm-none-eabi libnewlib-arm-none-eabi python3 python3-pil make gcc libc6-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /src
CMD ["make", "-j4"]
