#!/bin/sh
# Downloads the OpenFlights airport and route lists into this folder.
# OpenFlights data is published under the Open Database License (ODbL);
# keep the attribution (https://openflights.org/data.html) in your README.
set -e
cd "$(dirname "$0")"
BASE=https://raw.githubusercontent.com/jpatokal/openflights/master/data
curl -fsSL -o airports.dat "$BASE/airports.dat"
curl -fsSL -o routes.dat   "$BASE/routes.dat"
echo "downloaded: $(wc -l < airports.dat) airports, $(wc -l < routes.dat) routes"
