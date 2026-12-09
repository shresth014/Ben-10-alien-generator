# Build the C web server in a Linux container.
FROM gcc:14-bookworm AS build
WORKDIR /src
COPY main.c .
RUN gcc -std=c11 -Wall -Wextra -O2 main.c -o alien-generator

# Small runtime image.
FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /src/alien-generator /app/alien-generator
ENV PORT=10000
EXPOSE 10000
CMD ["/app/alien-generator"]
