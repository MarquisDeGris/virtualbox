#!/usr/bin/perl
# Part of the simulation, see run.sh: reads what "VBoxManage debugvm <vm> info
# pci verbose" prints (on stdin) and tells in one line where the memory of the
# devices on one bus is and what the bridge in front of that bus passes on to
# them, as the device model of the VM has it: what the firmware or the guest
# has written to the registers.
#
#   pciwin.pl <bus> [<least size of the largest region of memory, in bytes>]
#
# The line starts with "PCIWIN" and has
#   port=<address> io=<from>..<to> mem=<from>..<to> pref=<from>..<to>
#       the bridge whose secondary bus it is, with its three windows ("none"
#       for a window which is closed)
#   dev=<address> cmd=<command register> <region>=<from>..<to> ...
#       each function on the bus with its command register and its regions of
#       memory ("unset" for one without an address); "dev=<address>,absent"
#       for a function which does not answer
#   placed=yes
#       there is a function, every function which answers has the decoding of
#       memory on, each of its regions of memory has an address and is inside
#       a window of the bridge, and, with a size given, one region is that
#       large at least
#   placed=no,<why>
# Exit code 0 with placed=yes, 1 otherwise.

use strict;
use warnings;
no warnings 'portable';

my $bus  = @ARGV && $ARGV[0] =~ /^[0-9]+$/ ? $ARGV[0] + 0 : 1;
my $want = @ARGV > 1 && $ARGV[1] =~ /^[0-9]+$/ ? $ARGV[1] + 0 : 0;

my (@devs, $cur, %port, $inport);
while (my $line = <STDIN>) {
    $line =~ s/[\r\n]+$//;
    if ($line =~ /^\s*([0-9a-f]{2}):([0-9a-f]{2}\.[0-7]) (.+?): ([0-9a-f]{4})-([0-9a-f]{4}) /) {
        $cur = { bus => hex($1), addr => "$1:$2", vendor => $4, cmd => undef, regions => [] };
        push @devs, $cur;
        $inport = 0;
    }
    elsif ($line =~ /^\s*([0-9a-f]{2}:[0-9a-f]{2}\.[0-7]): bridge topology: primary=\d+ secondary=(\d+) /) {
        $inport = $2 == $bus;
        $port{addr} = $1 if $inport;
        $cur = undef;
    }
    elsif ($inport && $line =~ /^\s*behind bridge: I\/O (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)/) {
        $port{io} = [hex($1), hex($2)];
    }
    elsif ($inport && $line =~ /^\s*behind bridge: memory (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)/) {
        $port{mem} = [hex($1), hex($2)];
    }
    elsif ($inport && $line =~ /^\s*behind bridge: (?:\d+-bit )?prefetch memory (0x[0-9a-f]+)\.\.(0x[0-9a-f]+)/) {
        $port{pref} = [hex($1), hex($2)];
    }
    elsif ($cur && $line =~ /^\s*(IO|MMIO[0-9]*(?: PREFETCH)?) region #(\d+): ([0-9a-f]+)\.\.([0-9a-f]+)\s*$/) {
        push @{$cur->{regions}}, { io => $1 eq 'IO', n => $2, from => hex($3), to => hex($4) };
    }
    elsif ($cur && !defined($cur->{cmd}) && $line =~ /^\s*Command: ([0-9a-f]{4}), Status: /) {
        $cur->{cmd} = hex($1);
    }
}

sub window {
    my ($w) = @_;
    return 'none' if !$w || $w->[0] > $w->[1];
    return sprintf('%x..%x', $w->[0], $w->[1]);
}

sub inside {
    my ($r, $w) = @_;
    return $w && $w->[0] <= $w->[1] && $r->{from} >= $w->[0] && $r->{to} <= $w->[1];
}

my @out = ('PCIWIN');
my @why;
if (defined $port{addr}) {
    push @out, "port=$port{addr}", 'io=' . window($port{io}), 'mem=' . window($port{mem}), 'pref=' . window($port{pref});
} else {
    push @out, 'port=none';
    push @why, 'no-bridge-in-front-of-the-bus';
}

my ($answering, $largest) = (0, 0);
for my $d (grep { $_->{bus} == $bus } @devs) {
    if ($d->{vendor} eq 'ffff') {
        push @out, "dev=$d->{addr},absent";
        next;
    }
    $answering++;
    push @out, "dev=$d->{addr}", sprintf('cmd=%04x', $d->{cmd} // 0);
    push @why, "$d->{addr}-does-not-decode-memory" unless ($d->{cmd} // 0) & 2;
    for my $r (@{$d->{regions}}) {
        next if $r->{io};
        if (!$r->{from}) {
            push @out, "$r->{n}=unset";
            push @why, "$d->{addr}-region-$r->{n}-has-no-address";
            next;
        }
        push @out, sprintf('%d=%x..%x', $r->{n}, $r->{from}, $r->{to});
        my $size = $r->{to} - $r->{from} + 1;
        $largest = $size if $size > $largest;
        push @why, "$d->{addr}-region-$r->{n}-is-outside-the-windows"
            unless inside($r, $port{mem}) || inside($r, $port{pref});
    }
}
push @why, 'no-function-answers' unless $answering;
push @why, "no-region-of-$want-bytes" if $answering && $want && $largest < $want;

push @out, @why ? 'placed=no,' . join(',', @why) : 'placed=yes';
print join(' ', @out), "\n";
exit(@why ? 1 : 0);
