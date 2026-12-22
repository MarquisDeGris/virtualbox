#!/usr/bin/perl
# Part of the simulation, see run.sh: tells which counters of a VM moved
# between two dumps of its statistics ("VBoxManage debugvm <vm> statistics"),
# the ones which moved most first.  For a look at what a VM is busy with when
# its guest tells nothing, see diag_busy in vbox-phases.sh.  No check goes by
# what this prints.
#
#   statdelta.pl <first dump> <second dump> [<how many lines>]
#
# A line is "+<by how much> <name> (<unit>)".  What counts time or bytes is
# left out: those move by large numbers whatever the VM does.  Of a profile
# the number of its periods is taken.
use strict;
use warnings;

my ($first, $second, $max) = @ARGV;
die "usage: statdelta.pl <first dump> <second dump> [<how many lines>]\n" unless defined $second;
$max = 30 unless defined $max && $max =~ /^[0-9]+$/ && $max > 0;

sub load
{
    my ($file) = @_;
    my (%val, %unit);
    open(my $h, '<', $file) or return (\%val, \%unit);
    while (my $l = <$h>) {
        next unless $l =~ /\bname="([^"]+)"/;
        my $name = $1;
        my $unit = $l =~ /\bunit="([^"]*)"/ ? $1 : '';
        my $v;
        if ($l =~ /\bcPeriods="([0-9]+)"/) {
            $v = $1;
            $unit = 'periods';
        } elsif ($l =~ /\b(?:c|val)="([0-9]+)"/) {
            $v = $1;
            next if $unit =~ /^(?:ns|us|ms|s|bytes|ticks|pages|%)/;
        } else {
            next;
        }
        $val{$name} = $v;
        $unit{$name} = $unit;
    }
    close($h);
    return (\%val, \%unit);
}

my ($v1, $u1) = load($first);
my ($v2, $u2) = load($second);
if (!%$v1 || !%$v2) {
    print "nothing to compare: ", scalar(keys %$v1), " counters in the first dump, ", scalar(keys %$v2), " in the second\n";
    exit 1;
}

my @moved;
for my $name (keys %$v2) {
    next unless exists $v1->{$name};
    my $d = $v2->{$name} - $v1->{$name};
    push @moved, [ $name, $d ] if $d > 0;
}
@moved = sort { $b->[1] <=> $a->[1] || $a->[0] cmp $b->[0] } @moved;

print scalar(@moved), " of ", scalar(keys %$v2), " counters moved\n";
my $n = 0;
for my $m (@moved) {
    last if $n++ >= $max;
    printf "+%d %s (%s)\n", $m->[1], $m->[0], $u2->{$m->[0]};
}
exit 0;
