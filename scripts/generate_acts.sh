#!/usr/bin/env bash
# Regenerate the covering arrays with NIST ACTS instead of scripts/covering_array.py.
# ACTS is not in the Docker image (see models/README.md); put acts.jar at ACTS_JAR.
# Usage: ACTS_JAR=/path/to/acts.jar bash scripts/generate_acts.sh
# Then check the output: python3 scripts/covering_array.py --verify configs/libxml2-3way-acts.csv --strength 3
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ACTS_JAR:=/opt/acts/acts.jar}"
for t in 2 3; do
  java -Djava.awt.headless=true -Ddoi=$t -Doutput=csv -Dcheck=on \
       -jar "$ACTS_JAR" models/libxml2-acts.txt configs/libxml2-${t}way-acts.csv
  echo "Written: configs/libxml2-${t}way-acts.csv"
done
