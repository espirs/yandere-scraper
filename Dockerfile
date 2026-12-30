FROM debian:13-slim

RUN apt-get update
RUN apt-get install -y cmake make g++ libxml2-dev libcurl4-gnutls-dev libpq-dev

WORKDIR /src
COPY . .
RUN mkdir build && \
	CXX=$(which g++) \
	cmake -S . -B build && \
	make -C build

ENTRYPOINT ["/src/build/yandere_scraper"]
