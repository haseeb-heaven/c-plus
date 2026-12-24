#!/bin/sh
# Portable wall-clock bound for a command: coreutils timeout/gtimeout when
# present, Perl's alarm() otherwise (macOS ships no timeout(1)), and the bare
# command when neither exists.
bounded() { # seconds command...
    secs=$1; shift
    if command -v timeout >/dev/null 2>&1; then
        timeout "$secs" "$@"
    elif command -v gtimeout >/dev/null 2>&1; then
        gtimeout "$secs" "$@"
    elif command -v perl >/dev/null 2>&1; then
        perl -e 'my $t = shift; alarm $t; exec @ARGV or exit 127' "$secs" "$@"
    else
        "$@"
    fi
}
