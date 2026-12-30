FROM debian:13-slim AS build

RUN apt-get update
RUN apt-get install -y cmake make g++ libxml2-dev libcurl4-gnutls-dev libpq-dev

WORKDIR /src
COPY . .
RUN mkdir build && \
	CXX=$(which g++) \
	cmake -S . -B build && \
	make -C build

FROM debian:13-slim

RUN apt-get update
RUN apt-get install -y libxml2-dev libcurl4-gnutls-dev libpq-dev

WORKDIR /src
COPY --from=build /src/build/yandere_scraper yandere_scraper

ENTRYPOINT ["/src/yandere_scraper"]
