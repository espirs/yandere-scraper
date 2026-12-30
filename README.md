# Yandere Scraper

Web scraper that downloads the entire Yandere Simulator changelog and saves it in a database, also opening a CLI for queries.

Launching the project 24 hours after the last execution will prompt the user to update the database.

## Build

The project requires the libraries `libxml`, `libcurl` and `libpq`, check how to install them in your operating system.

The project uses CMake as the build system, so the project can easily be built with:
```bash
mkdir build
cmake -S . -B build
```

## Run

The project requires a database to connect to, which can easily be launched with the `docker-compose.yml` file. Make sure that Docker is installed in your system and run in the `./docker` directory:
```bash
docker compose up
```

This will also launch the scraper for the first time, downloading the archive into the database.

To connect to the database, some environment variables are required. Since the same variables are also read inside the `docker-compose.yml` the suggested way is to add a file under `./docker/.env` containing the required variables:
```
POSTGRES_DB=yandere
POSTGRES_USER=YOUR-USER
POSTGRES_PASSWORD=YOUR-PASSWORD
POSTGRES_HOST=localhost // ignored by the docker-compose
POSTGRES_PORT=5432
```

You can then run the app using:
```bash
env (cat ./docker/.env | xargs) build/yandere_scraper
```

Once in the CLI application, you can type '\h' or 'help' to get a list of commands.

To run the CLI interactively directly from the docker image without building it locally, run the following command in the `./docker` directory:
```bash
docker compose run -t yandere_scraper
```
