#!/usr/bin/env bash
# tls.c against real TLS servers on this machine: a good certificate answers, every bad one is refused.
# Usage: tls_live.sh <build folder>. Run by `make test-tls`.
set -euo pipefail
cd "$1"
rm -rf servers && mkdir servers && cd servers
pids=()
trap 'kill "${pids[@]}" 2> /dev/null || true' EXIT

leaf() { # <name> <DNS name> <CA> [extra openssl x509 options]
    local name=$1 dns=$2 ca=$3; shift 3
    openssl req -newkey rsa:2048 -nodes -keyout "$name.key" -out "$name.csr" -subj "/CN=$dns" 2> /dev/null
    openssl x509 -req -in "$name.csr" -CA "$ca.pem" -CAkey "$ca.key" -CAcreateserial -out "$name.pem" \
        -extfile <(printf 'subjectAltName=DNS:%s' "$dns") "$@" 2> /dev/null
}
cp ../ca.pem ../ca.key .
openssl req -x509 -newkey rsa:2048 -nodes -keyout other.key -out other.pem -days 2 -subj "/CN=Stranger CA" 2> /dev/null
leaf good localhost ca -days 2
leaf wrongname example.org ca -days 2
leaf stranger localhost other -days 2
# OpenSSL 3.4 took the dates and gave up negative days
if openssl x509 -help 2>&1 | grep -q -- -not_before; then old=(-not_before 20200101000000Z -not_after 20200201000000Z); else old=(-days -1); fi
leaf expired localhost ca "${old[@]}"

serve() { # <name> <port>
    openssl s_server -accept "$2" -cert "$1.pem" -key "$1.key" -www -quiet > /dev/null 2>&1 & pids+=($!)
}
serve good 18441; serve wrongname 18442; serve stranger 18443; serve expired 18444
sleep 1
bad=0
../test_tls_live https://localhost:18441/ ok || bad=1
../test_tls_live https://localhost:18442/ "certificate not trusted" || bad=1
../test_tls_live https://localhost:18443/ "certificate not trusted" || bad=1
../test_tls_live https://localhost:18444/ "certificate out of date" || bad=1
../test_tls_live https://localhost:18449/ "no answer" || bad=1
exit $bad
