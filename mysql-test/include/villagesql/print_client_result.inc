# Print the output file of a client started with --exec_in_background, without
# the "Using a password on the command line" warning the client writes first.
#
# Parameters:
#   $print_file  the client's output file

--let PRINT_CLIENT_FILE = $print_file
--perl
my $f = $ENV{PRINT_CLIENT_FILE};
open(my $fh, '<', $f) or die "Unable to open $f: $!";
print grep { !/^mysql: \[Warning\] Using a password/ } <$fh>;
close($fh);
EOF
