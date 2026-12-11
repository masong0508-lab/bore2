#!/usr/bin/env bash
# Noble runner images ship additional vendor repositories that are not
# needed by the BORE 2 build. Use only the signed Ubuntu package sources.
set -euo pipefail
if (( $# == 0 )); then
  echo 'Usage: install-ubuntu-packages.sh package [...]' >&2
  exit 2
fi
sources=/etc/apt/sources.list.d/ubuntu.sources
if [[ ! -r "$sources" ]]; then
  echo "Missing Ubuntu 24.04 source list: $sources" >&2
  exit 1
fi
options=(-o "Dir::Etc::sourcelist=$sources" -o 'Dir::Etc::sourceparts=-' -o 'Acquire::Retries=3')
sudo apt-get "${options[@]}" -o 'APT::Update::Error-Mode=any' update
sudo apt-get "${options[@]}" install -y "$@"
