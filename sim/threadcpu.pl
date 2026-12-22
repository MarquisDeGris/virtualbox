#!/usr/bin/perl
# Which threads of a process use a processor.  Reads the times the kernel
# keeps for each thread of the process, waits, reads them again, and prints
# the threads whose times moved in between, the busiest first.  Of the time
# in user mode it tells how much was time of a guest: KVM counts the time a
# virtual processor runs as that, so a thread of a VM which computes on its
# own and one which lets the guest compute can be told apart.
#
# Usage: threadcpu.pl <pid> [<seconds> [<how many lines>]]
#
# THREADCPU_PROC names another directory than /proc to read from (for trying
# this out).

use strict;
use warnings;

my ($pid, $secs, $max) = @ARGV;
die "usage: threadcpu.pl <pid> [<seconds> [<how many lines>]]\n" unless defined $pid && $pid =~ /^\d+$/;
$secs = 5  unless defined $secs && $secs =~ /^\d+$/;
$max  = 12 unless defined $max  && $max  =~ /^\d+$/;
my $proc = $ENV{THREADCPU_PROC} || '/proc';

# The times are in ticks of a hundredth of a second.
sub snap
{
    my %t;
    foreach my $f (glob("$proc/$pid/task/*/stat")) {
        open(my $fh, '<', $f) or next;
        my $l = <$fh>;
        close($fh);
        # The name is in brackets and can have blanks and brackets of its own.
        next unless defined $l && $l =~ /^(\d+) \((.*)\) (.*)$/s;
        my ($tid, $name) = ($1, $2);
        my @r = split(' ', $3);
        # @r begins with the 3rd field of the line: 14 and 15 are the time in
        # user mode and in the kernel, 43 the part of the first as a guest.
        next unless @r > 12;
        $t{$tid} = { name => $name, user => $r[11], sys => $r[12], guest => (defined $r[40] ? $r[40] : 0) };
    }
    return \%t;
}

my $first = snap();
die "nothing to read for process $pid\n" unless %$first;
sleep($secs);
my $second = snap();
die "process $pid is gone\n" unless %$second;

my @moved;
foreach my $tid (keys %$second) {
    my $old = $first->{$tid} || { user => 0, sys => 0, guest => 0 };
    my $u = $second->{$tid}{user}  - $old->{user};
    my $s = $second->{$tid}{sys}   - $old->{sys};
    my $g = $second->{$tid}{guest} - $old->{guest};
    next unless $u > 0 || $s > 0;
    push @moved, [ $u + $s, $tid, $second->{$tid}{name}, $u, $s, $g ];
}
printf "%d threads, %d of them used a processor in %d s\n", scalar(keys %$second), scalar(@moved), $secs;
my $n = 0;
foreach my $m (sort { $b->[0] <=> $a->[0] || $a->[1] <=> $b->[1] } @moved) {
    last if $n++ >= $max;
    printf "%6d ms  %s (thread %d): %d ms in user mode, %d ms of that as a guest, %d ms in the kernel\n",
           $m->[0] * 10, $m->[2], $m->[1], $m->[3] * 10, $m->[5] * 10, $m->[4] * 10;
}
exit 0;
