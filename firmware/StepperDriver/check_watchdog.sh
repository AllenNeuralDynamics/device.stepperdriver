#!/bin/sh
# Check a linked image for the watchdog wiring (WATCHDOG_PLAN.md). The watchdog fails
# silently: an image without its enable or its feed works normally until the day it is
# needed. Run by `make` after every link; usage: check_watchdog.sh <objdump> <elf>
#   - main calls wd_arm, and wd_arm calls wdt_enable (the long start-up period)
#   - core_callback_t_1ms calls wd_settle, and wd_settle calls wdt_enable (the running period)
#   - wdr appears exactly twice: in core_callback_t_1ms and in __wrap_eeprom_wr_byte
#   - the core reaches eeprom_wr_byte and wdt_reset_device only through the wrappers
set -e
export LC_ALL=C   # sort order of the wdr list
OBJDUMP=$1
ELF=$2
DIS=$($OBJDUMP -d "$ELF")

fail() { echo "check_watchdog: $1" >&2; exit 1; }

calls() {  # calls <caller> <callee>: number of calls (or tail jumps) from caller to callee
	echo "$DIS" | awk -v from="<$1>:" -v to="<$2>" '
		/^[0-9a-f]+ <.*>:$/ { fn = $2 }
		fn == from && /call|jmp/ && $NF == to { n++ }
		END { print n + 0 }'
}

[ "$(calls main wd_arm)" -ge 1 ]        || fail "main does not call wd_arm"
[ "$(calls wd_arm wdt_enable)" -ge 1 ]  || fail "wd_arm does not call wdt_enable"
[ "$(calls core_callback_t_1ms wd_settle)" -ge 1 ] || fail "core_callback_t_1ms does not call wd_settle"
[ "$(calls wd_settle wdt_enable)" -ge 1 ] || fail "wd_settle does not call wdt_enable"

WDR=$(echo "$DIS" | awk '/^[0-9a-f]+ <.*>:$/ { fn = $2 } /\twdr/ { print fn }' | sort | tr '\n' ' ')
[ "$WDR" = "<__wrap_eeprom_wr_byte>: <core_callback_t_1ms>: " ] \
	|| fail "wdr must appear once in core_callback_t_1ms and once in __wrap_eeprom_wr_byte; found in: ${WDR:-nothing}"

for f in eeprom_wr_byte wdt_reset_device; do
	BAD=$(echo "$DIS" | awk -v to="<$f>" '
		/^[0-9a-f]+ <.*>:$/ { fn = $2 }
		/call|jmp/ && $NF == to && fn != "<__wrap_'$f'>:" && fn != "<'$f'>:" { print fn }' | sort -u | tr '\n' ' ')
	[ -z "$BAD" ] || fail "$f is called directly, not through __wrap_$f, from: $BAD"
	[ "$(echo "$DIS" | grep -c "<__wrap_$f>:")" -eq 1 ] || fail "__wrap_$f is missing (link without -Wl,--wrap=$f?)"
done

echo "check_watchdog: $ELF: enable in main, feeds in core_callback_t_1ms and __wrap_eeprom_wr_byte, core calls wrapped"
