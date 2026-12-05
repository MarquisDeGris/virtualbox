#!/usr/bin/perl
# Part of the simulation, see vbox-phases.sh (phase offremove): waits until a
# line is in the log of a VM and writes "1" to a file then, which is how the
# host asks for a device when the file is "remove" of that device in sysfs.
# The write returns when the device was let go of.
#
# usage: offwatch.pl <log> <regex of the line, or nothing for at once> <milliseconds to wait after the line> <file to write to> <seconds to wait for the line>
#
# Says on its output how long it waited for the line and how long the write
# took.  Ends with 0 after the write, with 3 when the line did not come, with
# 4 when the write failed.
use strict;
use warnings;

my ($log, $re, $extra, $target, $limit) = @ARGV;
die "usage: offwatch.pl <log> <regex> <ms> <file> <seconds>\n" unless defined $limit;

# The time in fractions of a second where the module for it is there.
my $now = sub { return time(); };
if (eval { require "Time/HiRes.pm"; 1 }) {
    my $f = ("Time" . (":" x 2) . "HiRes")->can("time");
    $now = $f if $f;
}
sub nap { select(undef, undef, undef, $_[0]); }
sub ms  { return sprintf("%.0f", ($_[0]) * 1000); }

my $t0 = $now->();
if ($re ne "") {
    my ($fh, $tail, $seen) = (undef, "", 0);
    while (!$seen) {
        if ($now->() - $t0 > $limit) {
            print "the line did not come in $limit s\n";
            exit 3;
        }
        if (!$fh && !open($fh, "<:raw", $log)) {
            $fh = undef;
            nap(0.01);
            next;
        }
        my $got = sysread($fh, my $chunk, 65536);
        if ($got) {
            $tail .= $chunk;
            $seen = 1 if $tail =~ /$re/;
            # What is kept is more than a line is long, so a line which comes
            # in two pieces is seen whole.
            $tail = substr($tail, -2000) if length($tail) > 2000;
        } else {
            nap(0.001);
        }
    }
    close($fh);
}
my $t1 = $now->();
nap($extra / 1000) if $extra > 0;
my $t2 = $now->();
my $out;
if (!open($out, ">", $target)) {
    print "the line was there after " . ms($t1 - $t0) . " ms; $target can not be opened: $!\n";
    exit 4;
}
my $ok = syswrite($out, "1\n");
my $err = $!;
my $t3 = $now->();
close($out);
if (!defined $ok) {
    print "the line was there after " . ms($t1 - $t0) . " ms; the write failed after " . ms($t3 - $t2) . " ms: $err\n";
    exit 4;
}
print "the line was there after " . ms($t1 - $t0) . " ms; the write was made " . ms($t2 - $t1) . " ms after it and took " . ms($t3 - $t2) . " ms\n";
exit 0;
