#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output=$(mktemp -d "${TMPDIR:-/tmp}/npc-buyer-panel.XXXXXX")
trap 'rm -rf "$output"' EXIT HUP INT TERM
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out "$output/key.pem" 2>/dev/null
openssl pkey -in "$output/key.pem" -pubout -out "$output/public.pem"
openssl pkey -in "$output/key.pem" -pubout -outform DER -out "$output/public.der"
"${PHP:-php}" "$project_dir/tests/buyer_panel_test.php" "$output/key.pem" "$output/session.json"
"${CXX:-c++}" -std=c++17 -O1 "$project_dir/tests/lease_verify_cli.cpp" -lcrypto -o "$output/verify"
python3 - "$output" <<'PY'
from pathlib import Path
import hashlib,json,subprocess,sys,time
out=Path(sys.argv[1]);data=json.loads((out/'session.json').read_text())['data']
subprocess.run([str(out/'verify'),str(out/'public.pem'),hashlib.sha256((out/'public.der').read_bytes()).hexdigest(),
    'BUYER_TEST','12345678-1234-1234-1234-123456789012','a'*64,str(int(time.time()))],
    input=(data['payload']+'\n'+data['sig']+'\n').encode(),check=True)
print('Buyer panel signature accepted by native lease verification')
PY
