# Wait for a client started with --exec_in_background to write its result.
#
# The client writes a "Using a password on the command line" warning as soon as
# it starts, so a non-empty output file does not mean the client is done. This
# waits until the file holds a line other than that warning, or until the time
# runs out. Running out is not an error: a caller can use a short wait to give a
# client the chance to finish while it might also be blocked.
#
# Parameters:
#   $wait_for     the client's output file
#   $wait_tenths  how long to wait, in tenths of a second

--let WAIT_FOR_CLIENT_FILE = $wait_for
--let WAIT_FOR_CLIENT_TENTHS = $wait_tenths
--perl
my $f = $ENV{WAIT_FOR_CLIENT_FILE};
for (1 .. $ENV{WAIT_FOR_CLIENT_TENTHS}) {
  if (open(my $fh, '<', $f)) {
    my @result = grep { !/^mysql: \[Warning\] Using a password/ } <$fh>;
    close($fh);
    last if @result;
  }
  select(undef, undef, undef, 0.1);
}
EOF
