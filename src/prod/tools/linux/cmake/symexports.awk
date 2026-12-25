#!/usr/bin/awk -f
BEGIN {
    print "V1.0 {";
    print "    global:";
}
{
    gsub(/\r/,"", $0);

    # The native short-wchar CRT must not interpose on system libraries.
    if (private_wchar && $1 ~ /^w(cs|mem)/) next;

    if (NF && !match($0, /^[[:space:]]*;/) && !match($0, /^LIBRARY.*/) && !match($0, /^EXPORTS.*/))
    {
        print "         "  $0 ";";
    }
}
END {
    print "    local: *;"
    print "};";
}

