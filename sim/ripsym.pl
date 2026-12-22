#!/usr/bin/perl
# Names the function of a Linux kernel an address is in.  The kernel places
# itself at random when it starts, so this takes the symbol table the kernel
# was built with (System.map) and the address the running kernel has its text
# at (the symbol _text in its /proc/kallsyms, which the guest of the simulation
# tells when it starts).
#
# Usage: ripsym.pl <System.map> <address of _text in the running kernel> <address>...
#
# The addresses are hexadecimal, with or without 0x.  One line for each
# address: the address, and the symbol with the distance from it, or why
# there is none.

use strict;
use warnings;

my ($map, $text, @addrs) = @ARGV;
die "usage: ripsym.pl <System.map> <address of _text in the running kernel> <address>...\n"
    unless defined $map && defined $text && @addrs;

# The kernel and its symbols are in the upper 2 GB of the address space, so
# the lower half of an address is enough to tell them apart, and the numbers
# stay small enough for every perl.
sub low
{
    my ($hex) = @_;
    $hex = lc($hex);
    $hex =~ s/^0x//;
    return undef unless $hex =~ /^[0-9a-f]{1,16}$/;
    $hex = ('0' x (16 - length($hex))) . $hex;
    return undef unless substr($hex, 0, 8) eq 'ffffffff';
    return hex(substr($hex, 8));
}

my $runtext = low($text);
die "no address of the text of the running kernel ('$text')\n" unless defined $runtext && $runtext != 0;

open(my $fh, '<', $map) or die "$map: $!\n";
my (@sym, $maptext, $mapend);
while (my $l = <$fh>) {
    next unless $l =~ /^([0-9a-f]{16}) (\S) (\S+)/;
    my ($a, $type, $name) = (low($1), $2, $3);
    next unless defined $a;
    $maptext = $a if $name eq '_text'  && !defined $maptext;
    $mapend  = $a if $name eq '_etext' && !defined $mapend;
    push @sym, [ $a, $name ] if $type =~ /^[tTwW]$/;
}
close($fh);
die "$map has no _text and _etext\n" unless defined $maptext && defined $mapend;
@sym = sort { $a->[0] <=> $b->[0] } grep { $_->[0] >= $maptext && $_->[0] < $mapend } @sym;
die "$map has no functions\n" unless @sym;

my $shift = $runtext - $maptext;
foreach my $addr (@addrs) {
    my $a = low($addr);
    if (!defined $a) {
        print "$addr not an address of the kernel (user mode, or firmware)\n";
        next;
    }
    $a -= $shift;
    if ($a < $maptext || $a >= $mapend) {
        print "$addr outside the text of the kernel (a module, or data)\n";
        next;
    }
    my ($lo, $hi) = (0, $#sym);
    while ($lo < $hi) {
        my $mid = int(($lo + $hi + 1) / 2);
        if ($sym[$mid][0] <= $a) { $lo = $mid; } else { $hi = $mid - 1; }
    }
    if ($sym[$lo][0] > $a) {
        print "$addr before the first function of the kernel\n";
        next;
    }
    printf "%s %s+0x%x\n", $addr, $sym[$lo][1], $a - $sym[$lo][0];
}
exit 0;
