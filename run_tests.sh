#!/usr/bin/env bash
# run_tests.sh - builds the program, runs every validation case, and
# WRITES validation-results.csv from what actually happened.
# Nothing is hard-coded as "PASS": each status comes from a real check.
set -u
cd "$(dirname "$0")/.."
make -s || { echo "BUILD FAILED"; exit 1; }

BIN=./build/shipment_queue
RES=validation-results.csv
mkdir -p tests/logs tests/out
echo "test_id,test_case,expected,observed,pass_fail,evidence" > "$RES"

# CSV-quote a text value
q() { printf '"%s"' "${1//\"/\"\"}"; }
record() { printf '%s,%s,%s,%s,%s,%s\n' "$1" "$(q "$2")" "$(q "$3")" "$(q "$4")" "$5" "$(q "$6")" >> "$RES"; }
status() { if [ "$1" = "yes" ]; then echo PASS; else echo FAIL; fi; }

# INDEPENDENT oracle: sorts with awk+sort (no C++ involved).
# rank: high=0, medium=1, low=2; second key = row number keeps FIFO order.
oracle() {
  tail -n +2 "$1" | tr -d '\r' | awk -F, 'NF>0 && $1!="" {
      r = ($4=="high")?0 : ($4=="medium")?1 : 2; printf "%d %06d %s\n", r, NR, $1 }' \
    | sort -k1,1n -k2,2n | awk '{print $3}'
}
ids_of_output() { tail -n +2 "$1" | cut -d, -f2; }

run() { # run <id> <input>   -> sets RC
  $BIN "$2" "tests/out/$1.csv" > "tests/logs/$1.log" 2>&1; RC=$?
}

# ---------- T01 normal case: the supplied practice-data.csv ----------
run T01 data/practice-data.csv
exp_ids=$(oracle data/practice-data.csv); obs_ids=$(ids_of_output tests/out/T01.csv)
n=$(echo "$obs_ids" | wc -l)
ok=no; [ $RC -eq 0 ] && [ "$exp_ids" = "$obs_ids" ] && [ "$n" -eq 24 ] && grep -q "Cross-check: PASS" tests/logs/T01.log && ok=yes
record T01 "Normal input: practice-data.csv (24 rows)" \
  "Exit 0; 24 rows output; order = all high, then medium, then low; equal priority keeps input order; both STL approaches agree" \
  "Exit $RC; $n rows output; matches independent awk/sort oracle: $([ "$exp_ids" = "$obs_ids" ] && echo yes || echo no); first=$(echo "$obs_ids" | head -1), last=$(echo "$obs_ids" | tail -1)" \
  "$(status $ok)" "tests/logs/T01.log, tests/out/T01.csv"

# ---------- T02 empty input file ----------
run T02 tests/inputs/empty.csv
ok=no; [ $RC -eq 2 ] && grep -q "input file is empty" tests/logs/T02.log && [ ! -f tests/out/T02.csv ] && ok=yes
record T02 "Empty input file (0 bytes)" \
  "Exit 2; message 'input file is empty'; no output file created" \
  "Exit $RC; log: $(head -1 tests/logs/T02.log); output file created: $([ -f tests/out/T02.csv ] && echo yes || echo no)" \
  "$(status $ok)" "tests/logs/T02.log"

# ---------- T03 missing input file ----------
run T03 tests/inputs/does_not_exist.csv
ok=no; [ $RC -eq 2 ] && grep -q "cannot open input file" tests/logs/T03.log && ok=yes
record T03 "Missing input file (path does not exist)" \
  "Exit 2; message 'cannot open input file'" \
  "Exit $RC; log: $(head -1 tests/logs/T03.log)" "$(status $ok)" "tests/logs/T03.log"

# ---------- T04 constraint violations (invalid rows) ----------
run T04 tests/inputs/invalid_rows.csv
obs_ids=$(ids_of_output tests/out/T04.csv | tr '\n' ' ')
rej=$(grep -c '^REJECTED' tests/logs/T04.log)
ok=no; [ $RC -eq 0 ] && [ "$rej" -eq 4 ] && [ "$obs_ids" = "TEST-006 TEST-001 " ] && ok=yes
record T04 "Constraint violation: bad priority, weight>capacity, negative weight, non-numeric weight" \
  "Exit 0; 4 rows REJECTED with reasons (not silently fixed); only TEST-006 (high) then TEST-001 (low) output" \
  "Exit $RC; rejected=$rej; output order: $obs_ids" "$(status $ok)" "tests/logs/T04.log"

# ---------- T05 same priority keeps input order (FIFO ties) ----------
run T05 tests/inputs/ties.csv
exp_ids=$(oracle tests/inputs/ties.csv | tr '\n' ' '); obs_ids=$(ids_of_output tests/out/T05.csv | tr '\n' ' ')
ok=no; [ $RC -eq 0 ] && [ "$exp_ids" = "$obs_ids" ] && ok=yes
record T05 "Mixed priorities with ties (FIFO inside same priority)" \
  "$exp_ids" "$obs_ids" "$(status $ok)" "tests/logs/T05.log, tests/out/T05.csv"

# ---------- T06 worst case: input already in reverse priority order ----------
run T06 tests/inputs/reverse_order.csv
exp_ids=$(oracle tests/inputs/reverse_order.csv | tr '\n' ' '); obs_ids=$(ids_of_output tests/out/T06.csv | tr '\n' ' ')
ok=no; [ $RC -eq 0 ] && [ "$exp_ids" = "$obs_ids" ] && ok=yes
record T06 "Input in reverse order (low first, high last)" \
  "$exp_ids" "$obs_ids" "$(status $ok)" "tests/logs/T06.log, tests/out/T06.csv"

# ---------- T07 duplicate shipment_id ----------
run T07 tests/inputs/duplicate_id.csv
rej=$(grep -c 'duplicate shipment_id' tests/logs/T07.log); n=$(ids_of_output tests/out/T07.csv | wc -l)
ok=no; [ $RC -eq 0 ] && [ "$rej" -eq 1 ] && [ "$n" -eq 2 ] && ok=yes
record T07 "Duplicate shipment_id" \
  "Exit 0; second TEST-D1 rejected; 2 rows output" "Exit $RC; duplicate rejections=$rej; rows output=$n" \
  "$(status $ok)" "tests/logs/T07.log"

# ---------- T08 header only (no data rows) ----------
run T08 tests/inputs/header_only.csv
ok=no; [ $RC -eq 3 ] && grep -q "no valid shipments" tests/logs/T08.log && ok=yes
record T08 "Header only, no data rows" \
  "Exit 3; message 'no valid shipments to process'" "Exit $RC; log: $(tail -1 tests/logs/T08.log)" \
  "$(status $ok)" "tests/logs/T08.log"

# ---------- T09 wrong header ----------
run T09 tests/inputs/bad_header.csv
ok=no; [ $RC -eq 2 ] && grep -q "header must be exactly" tests/logs/T09.log && ok=yes
record T09 "Wrong column names in header" \
  "Exit 2; message 'header must be exactly ...'" "Exit $RC; log: $(tail -1 tests/logs/T09.log)" \
  "$(status $ok)" "tests/logs/T09.log"

# ---------- T10 no command-line arguments ----------
$BIN > tests/logs/T10.log 2>&1; RC=$?
ok=no; [ $RC -eq 1 ] && grep -q "Usage" tests/logs/T10.log && ok=yes
record T10 "Run program with no arguments" "Exit 1; usage message" "Exit $RC; log: $(head -1 tests/logs/T10.log)" \
  "$(status $ok)" "tests/logs/T10.log"

echo; echo "=== RESULTS ==="
grep -c ',PASS,' "$RES" | xargs echo "PASS:"
grep -c ',FAIL,' "$RES" | xargs echo "FAIL:"
grep -q ',FAIL,' "$RES" && exit 1 || exit 0
